// Copyright 2020 Espressif Systems (Shanghai) PTE LTD
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
#pragma once
#include <esp_err.h>

#ifdef __cplusplus
extern "C"
{
#endif

/** User-Node Mapping states */
typedef enum {
    /** Mapping does not exist or is not initialized */
    ESP_RMAKER_USER_MAPPING_RESET = 0,
    /** Mapping has started */
    ESP_RMAKER_USER_MAPPING_STARTED,
    /** Mapping request sent to cloud */
    ESP_RMAKER_USER_MAPPING_REQ_SENT,
    /** Mapping is done */
    ESP_RMAKER_USER_MAPPING_DONE,
} esp_rmaker_user_mapping_state_t;

/**
 * Get User-Node mapping state
 *
 * This returns the current user-node mapping state.
 *
 * @return user mapping state
 */
esp_rmaker_user_mapping_state_t esp_rmaker_user_node_mapping_get_state(void);

/**
 * @brief Read the persisted User-Node mapping state without initializing RainMaker Core.
 *
 * This API checks only the persistent proof maintained by the RainMaker User Mapping
 * implementation. It does not start the RainMaker work queue, MQTT, claiming or network
 * provisioning. Applications should use this when boot-time policy needs to distinguish a
 * node which has already completed User-Node mapping from a node which has never been mapped.
 *
 * When CONFIG_ESP_RMAKER_USER_ID_CHECK is enabled, a missing persisted user id is reported as
 * ESP_RMAKER_USER_MAPPING_RESET and a valid non-empty persisted user id is reported as
 * ESP_RMAKER_USER_MAPPING_DONE. Storage errors are returned to the caller instead of being
 * converted to RESET, so a damaged/unavailable NVS cannot be mistaken for an unbound node.
 *
 * @param[out] state Output persistent mapping state. The output is set to
 *                   ESP_RMAKER_USER_MAPPING_RESET before storage is inspected.
 *
 * @return ESP_OK when the persistent state was read successfully, including the normal
 *         "not mapped yet" case.
 * @return ESP_ERR_NOT_SUPPORTED when CONFIG_ESP_RMAKER_USER_ID_CHECK is disabled.
 * @return ESP_ERR_INVALID_ARG when state is NULL.
 * @return Other NVS errors when persistent storage cannot be inspected reliably.
 */
esp_err_t esp_rmaker_user_node_mapping_get_persisted_state(
    esp_rmaker_user_mapping_state_t *state);

/**
 * Create User Mapping Endpoint
 *
 * This will create a custom provisioning endpoint for user-node mapping.
 * This should be called after network_prov_mgr_init()/wifi_prov_mgr_init() but before
 * network_prov_mgr_start_provisioning()/wifi_prov_mgr_start_provisioning()
 *
 * @return ESP_OK on success
 * @return error on failure
 */
esp_err_t esp_rmaker_user_mapping_endpoint_create(void);

/**
 * Register User Mapping Endpoint
 *
 * This will register the callback for the custom provisioning endpoint
 * for user-node mapping which was created with esp_rmaker_user_mapping_endpoint_create().
 * This should be called immediately after network_prov_mgr_start_provisioning()/wifi_prov_mgr_start_provisioning().
 *
 * @return ESP_OK on success
 * @return error on failure
 */
esp_err_t esp_rmaker_user_mapping_endpoint_register(void);

/** Add User-Node mapping
 *
 * This call will start the user-node mapping workflow on the node.
 * This is automatically called if you have used esp_rmaker_user_mapping_endpoint_register().
 * Use this API only if you want to trigger the user-node mapping after the Wi-Fi provisioning
 * has already been done.
 *
 * @param[in] user_id The User identifier received from the client (Phone app/CLI)
 * @param[in] secret_key The Secret key received from the client (Phone app/CLI)
 *
 * @return ESP_OK if the workflow was successfully triggered. This does not guarantee success
 * of the actual mapping. The mapping status needs to be checked separately by the clients.
 * @return error on failure.
 */
esp_err_t esp_rmaker_start_user_node_mapping(char *user_id, char *secret_key);
#ifdef __cplusplus
}
#endif
