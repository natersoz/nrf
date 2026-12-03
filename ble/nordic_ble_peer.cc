/**
 * @file ble/nordic_ble_peer.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/nordic_ble_peer.h"
#include "ble/nordic_ble_event_observer.h"
#include "logger.h"
#include "nrf_cmsis.h"

#include <ble_conn_state.h>
#include <peer_manager.h>
#include <peer_manager_handler.h>

/// The state of a ble_peer_delete_all() request.
enum class peers_delete { idle, pending, succeeded, failed };
static peers_delete volatile peers_delete_state = peers_delete::idle;

/**@brief Function for handling Peer Manager events.
 *
 * @param[in] p_evt  Peer Manager event.
 */
static void pm_evt_handler(pm_evt_t const * p_evt)
{
    // Rank the peers as they connect and bond. When the flash is full run
    // garbage collection; when that frees nothing delete the peer which
    // connected least recently.
    pm_handler_flash_clean(p_evt);

    switch (p_evt->evt_id)
    {
        case PM_EVT_BONDED_PEER_CONNECTED:
        {
            logger &logger = logger::instance();
            logger.info("Connected to a previously bonded device.");
        } break;

        case PM_EVT_CONN_SEC_SUCCEEDED:
        {
            logger &logger = logger::instance();
            logger.info("Connection secured: role: %u, conn_handle: 0x%04x, procedure: %u.",
                        static_cast<unsigned int>(ble_conn_state_role(p_evt->conn_handle)),
                        p_evt->conn_handle,
                        static_cast<unsigned int>(p_evt->params.conn_sec_succeeded.procedure));
        } break;

        case PM_EVT_CONN_SEC_FAILED:
        {
            logger::instance().warn(
                "Connection security failed: conn_handle: 0x%04x, procedure: %u, error: 0x%04x, source: %u",
                p_evt->conn_handle,
                p_evt->params.conn_sec_failed.procedure,
                p_evt->params.conn_sec_failed.error,
                p_evt->params.conn_sec_failed.error_src);

            /* Often, when securing fails, it shouldn't be restarted, for security reasons.
             * Other times, it can be restarted directly.
             * Sometimes it can be restarted, but only after changing some Security Parameters.
             * Sometimes, it cannot be restarted until the link is disconnected and reconnected.
             * Sometimes it is impossible, to secure the link, or the peer device does not support it.
             * How to handle this error is highly application dependent. */
        } break;

        case PM_EVT_CONN_SEC_CONFIG_REQ:
        {
            // Reject pairing request from an already bonded peer.
            pm_conn_sec_config_t conn_sec_config = {.allow_repairing = false};
            pm_conn_sec_config_reply(p_evt->conn_handle, &conn_sec_config);
        } break;

        case PM_EVT_PEERS_DELETE_SUCCEEDED:
        {
            peers_delete_state = peers_delete::succeeded;
        } break;

        case PM_EVT_LOCAL_DB_CACHE_APPLIED:
        {
            // The CCCDs of the peer have been set by the peer manager.
            nordic::gatts_cccd_sync(p_evt->conn_handle);
        } break;

        case PM_EVT_LOCAL_DB_CACHE_APPLY_FAILED:
        {
            // Some of the CCCDs may have been set.
            nordic::gatts_cccd_sync(p_evt->conn_handle);

            // The local database has likely changed, send service changed indications.
            pm_local_database_has_changed();
        } break;

        // Flash operations can fail at run time; log them and continue.
        case PM_EVT_PEER_DATA_UPDATE_FAILED:
        {
            logger::instance().error(
                "peer data update failed: peer: %u, data: %u, error: 0x%04x",
                static_cast<unsigned int>(p_evt->peer_id),
                static_cast<unsigned int>(p_evt->params.peer_data_update_failed.data_id),
                p_evt->params.peer_data_update_failed.error);
        } break;

        case PM_EVT_PEER_DELETE_FAILED:
        {
            logger::instance().error(
                "peer delete failed: peer: %u, error: 0x%04x",
                static_cast<unsigned int>(p_evt->peer_id),
                p_evt->params.peer_delete_failed.error);
        } break;

        case PM_EVT_PEERS_DELETE_FAILED:
        {
            logger::instance().error(
                "peers delete failed: error: 0x%04x",
                p_evt->params.peers_delete_failed_evt.error);
            peers_delete_state = peers_delete::failed;
        } break;

        case PM_EVT_ERROR_UNEXPECTED:
        {
            ASSERT(p_evt->params.error_unexpected.error == NRF_SUCCESS);
        } break;

        case PM_EVT_STORAGE_FULL:           // Handled by pm_handler_flash_clean().
        case PM_EVT_CONN_SEC_START:
        case PM_EVT_PEER_DATA_UPDATE_SUCCEEDED:
        case PM_EVT_PEER_DELETE_SUCCEEDED:
        case PM_EVT_SERVICE_CHANGED_IND_SENT:
        case PM_EVT_SERVICE_CHANGED_IND_CONFIRMED:
        default:
            break;
    }
}

static bool volatile is_peer_manager_initialized = false;

bool ble_peer_is_initialized()
{
    return is_peer_manager_initialized;
}

bool ble_peer_is_bonded(uint16_t connection_handle)
{
    pm_peer_id_t peer_id = PM_PEER_ID_INVALID;
    ret_code_t const error_code = pm_peer_id_get(connection_handle, &peer_id);
    return (error_code == NRF_SUCCESS) and (peer_id != PM_PEER_ID_INVALID);
}

bool ble_peer_delete_all()
{
    logger& logger = logger::instance();

    peers_delete_state = peers_delete::pending;
    ret_code_t const error_code = pm_peers_delete();
    if (error_code != NRF_SUCCESS)
    {
        logger.error("pm_peers_delete() failed: 0x%04x", error_code);
        peers_delete_state = peers_delete::idle;
        return false;
    }

    // With no bonds stored the event has already been sent.
    while (peers_delete_state == peers_delete::pending)
    {
        logger.flush();
        __WFE();
    }

    bool const deleted = (peers_delete_state == peers_delete::succeeded);
    peers_delete_state = peers_delete::idle;

    if (deleted)
    {
        logger.info("Bonds deleted.");
    }
    else
    {
        logger.error("Bond deletion failed.");
    }

    return deleted;
}

void ble_peer_init()
{
    logger& logger = logger::instance();

    ret_code_t error_code = pm_init();
    if (error_code != NRF_SUCCESS)
    {
        logger.error("pm_init() failed: 0x%04x", error_code);
        return;
    }

    ble_gap_sec_params_t sec_param;
    memset(&sec_param, 0, sizeof(ble_gap_sec_params_t));

    // Security parameters to be used for all security procedures.
    sec_param.bond           = true;            // bonding enable
    sec_param.mitm           = false;           // man-in-the-middle protection
    sec_param.lesc           = false;           // secure connection required
    sec_param.keypress       = false;           // enable keypress notifications
    sec_param.io_caps        = BLE_GAP_IO_CAPS_NONE;
    sec_param.oob            = false;           // out of band authentication
    sec_param.min_key_size   = 16u;             // refuse reduced key sizes
    sec_param.max_key_size   = 16u;
    sec_param.kdist_own.enc  = true;            // long term key and master id
    sec_param.kdist_own.id   = true;            // identity resolving key/address
    sec_param.kdist_peer.enc = true;
    sec_param.kdist_peer.id  = true;

    error_code = pm_sec_params_set(&sec_param);
    if (error_code != NRF_SUCCESS)
    {
        logger.error("pm_sec_params_set() failed: 0x%04x", error_code);
        return;
    }

    error_code = pm_register(pm_evt_handler);
    if (error_code != NRF_SUCCESS)
    {
        logger.error("pm_register() failed: 0x%04x", error_code);
        return;
    }

    is_peer_manager_initialized = true;
}
