/*
 * SPDX-FileCopyrightText: 2020-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <nvs.h>

#include <esp_rmaker_user_mapping.h>

#include "esp_rmaker_internal.h"

/*
 * 这些键名仍然属于 RainMaker User-Node Mapping 组件自身的持久化契约。
 * 应用层只调用公开 API，不应复制或依赖这些字符串。
 */
#define USER_MAPPING_NVS_NAMESPACE  "user_mapping"
#define USER_ID_NVS_NAME            "user_id"

esp_err_t esp_rmaker_user_node_mapping_get_persisted_state(
    esp_rmaker_user_mapping_state_t *state)
{
    if (state == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    /*
     * 默认先给出 RESET，只有成功读到一个非空的已确认 user_id 才提升为 DONE。
     * 这样 NVS_NOT_FOUND 是正常的“尚未绑定”，而真实 NVS 错误会原样返回给调用者。
     */
    *state = ESP_RMAKER_USER_MAPPING_RESET;

#ifndef CONFIG_ESP_RMAKER_USER_ID_CHECK
    /*
     * USER_ID_CHECK 关闭时，RainMaker 不保存可作为重启后绑定证明的 user_id。
     * 此时不能把运行期默认状态冒充为持久化云绑定事实。
     */
    return ESP_ERR_NOT_SUPPORTED;
#else
    nvs_handle_t handle;
    esp_err_t err = nvs_open_from_partition(ESP_RMAKER_NVS_PART_NAME,
                                            USER_MAPPING_NVS_NAMESPACE,
                                            NVS_READONLY,
                                            &handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK;
    }
    if (err != ESP_OK) {
        return err;
    }

    size_t len = 0;
    err = nvs_get_blob(handle, USER_ID_NVS_NAME, NULL, &len);
    nvs_close(handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK;
    }
    if (err != ESP_OK) {
        return err;
    }
    if (len == 0U) {
        return ESP_ERR_INVALID_STATE;
    }

    /*
     * 现有 RainMaker 实现只在 User-Node Mapping 消息获得云端 PUBACK 后保存 user_id。
     * 因此非空 user_id 可作为重启后“云端用户映射已完成”的持久化证明。
     */
    *state = ESP_RMAKER_USER_MAPPING_DONE;
    return ESP_OK;
#endif
}
