/**
  ******************************************************************************
  * @file    network.c
  * @author  AST Embedded Analytics Research Platform
  * @date    2026-04-28T00:41:22+0000
  * @brief   AI Tool Automatic Code Generator for Embedded NN computing
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  ******************************************************************************
  */

#include "ai_lite_inspect.h"
#include "ai_platform_interface.h"
#include "layers.h"
#include "core_convert.h"
#include "network.h"
#include "network_details.h"
#include "network_data.h"
#include "stai_events.h"

#include "lite_operators.h"

#include "ai_lite_inspect.h"
/*****************************************************************************/
#define STAI_INTERNAL_API_MAJOR               (1)
#define STAI_INTERNAL_API_MINOR               (0)
#define STAI_INTERNAL_API_MICRO               (0)

#define STAI_MAGIC                            (0xB1C00100)

/*****************************************************************************/
#define _STAI_CONCAT_ARG(a, b)     a ## b
#define STAI_CONCAT(a, b)         _STAI_CONCAT_ARG(a, b)

/*!  STAI_CAST SECTION                       *********************************/
#define STAI_CAST(type, expr) \
  ((type)(expr))


/*****************************************************************************/
#define STAI_SIZE(_size) \
  ((stai_size)(_size))

/*****************************************************************************/
#define STAI_INIT_BUFFER(_flags, _size, _address) \
  { \
    .size = (_size), \
    .address = (uintptr_t)(_address), \
    .flags = (_flags), \
  }

#define STAI_INIT_TENSOR(_name, _flags, _fmt, _size_bytes, _shape, _scale, _zeropoint) \
  { \
    .size_bytes = (_size_bytes), \
    .flags = (_flags), \
    .format = (stai_format)(_fmt), \
    .shape = STAI_PACK(_shape), \
    .scale = STAI_PACK(_scale), \
    .zeropoint = STAI_PACK(_zeropoint), \
    .name = (_name) \
  }

#define STAI_INIT_ARRAY(_size, _ptr) \
  { .size = STAI_SIZE(_size), .data = STAI_PACK(_ptr) }


#define STAI_CAST_ARRAY(_type, _size, _ptr) \
  { .size = STAI_SIZE(_size), .data = (_type)STAI_PACK(_ptr) }


#define STAI_DECLARE_ARRAY(_type, _size, ...) \
  { .size = STAI_SIZE(_size), .data = (_type[_size]) { STAI_PACK(__VA_ARGS__) } }


#define STAI_EMPTY_ARRAY() \
  { .size = 0, .data = NULL }


#define STAI_INIT_VERSION(_major, _minor, _micro) \
  { .major = (_major), .minor = (_minor), .micro = (_micro), .reserved = 0x0 }

/*****************************************************************************/
/**  Getters and setters  **/

#define STAI_GET_ARRAY_SIZE(nd_array) \
  (nd_array.size)


#define STAI_GET_ARRAY_ELEM(nd_array, pos) \
  (nd_array.data[(pos)])

#define _STAI_SET_ERROR(net_ctx, cond, value, exit) { \
  if (!(net_ctx)) { return STAI_ERROR_NETWORK_INVALID_CONTEXT_HANDLE; } \
  if (((uintptr_t)net_ctx) & (_STAI_CONTEXT_ALIGNMENT-1)) { return STAI_ERROR_NETWORK_INVALID_CONTEXT_ALIGNMENT; } \
  if (((value) >= STAI_ERROR_GENERIC) && (cond)) { \
    if ((net_ctx)->_return_code == STAI_SUCCESS) { \
      (net_ctx)->_return_code = (value); \
    } \
    return (exit); \
  } \
}

/*****************************************************************************/
/* TODO REMOVE THESE TWO MACROS */
#define STAI_EVENT_NODE_START_CB
#define STAI_EVENT_NODE_STOP_CB

#ifdef STAI_EVENT_NODE_START_CB
#ifndef _STAI_NETWORK_EVENT_NODE_START_CB
  #define _STAI_NETWORK_EVENT_NODE_START_CB(_node_id, _buffers_size, ...) \
  if (net_ctx->_callback) { \
    const stai_event_node_start_stop _start_event = { \
      .node_id=(_node_id), \
      .buffers={ \
        .size=(_buffers_size), \
        .data=(stai_ptr const*)(const stai_ptr[_buffers_size])STAI_PACK(__VA_ARGS__) \
      } \
    }; \
    net_ctx->_callback(net_ctx->_callback_cookie, STAI_EVENT_NODE_START, (const void*)&_start_event); \
  }
#endif
#else
  #define _STAI_NETWORK_EVENT_NODE_START_CB(_node_id, _buffers_size, ...) \
    do { /* _STAI_NETWORK_EVENT_NODE_START_CB() */ } while(0);
#endif      /* STAI_EVENT_NODE_START_CB */

#ifdef STAI_EVENT_NODE_STOP_CB
#ifndef _STAI_NETWORK_EVENT_NODE_STOP_CB
  #define _STAI_NETWORK_EVENT_NODE_STOP_CB(_node_id, _buffers_size, ...) \
  if (net_ctx->_callback) { \
    const stai_event_node_start_stop _stop_event = { \
      .node_id=(_node_id), \
      .buffers={ \
        .size=(_buffers_size), \
        .data=(stai_ptr const*)(stai_ptr[_buffers_size])STAI_PACK(__VA_ARGS__) \
      } \
    }; \
    net_ctx->_callback(net_ctx->_callback_cookie, STAI_EVENT_NODE_STOP, (const void*)&_stop_event); \
  }
#endif
#else
  #define _STAI_NETWORK_EVENT_NODE_STOP_CB(_node_id, _buffers_size, ...) \
    do { /* _STAI_NETWORK_EVENT_NODE_STOP_CB() */ } while(0);
#endif      /* STAI_EVENT_NODE_STOP_CB */


/*****************************************************************************/
#define _STAI_NETWORK_MODEL_SIGNATURE     "0xdf3dc6081b43a206b8c70cd93540949c"
#define _STAI_NETWORK_DATETIME            "2026-04-28T00:41:22+0000"
#define _STAI_NETWORK_COMPILE_DATETIME    __DATE__ " " __TIME__

#define _STAI_CONTEXT_ALIGNMENT        STAI_NETWORK_CONTEXT_ALIGNMENT

/*****************************************************************************/
#define g_network_activations_1     (NULL)




#if defined(HAVE_NETWORK_INFO)
/*****************************************************************************/
static const stai_network_info g_network_info = {
  .model_signature = _STAI_NETWORK_MODEL_SIGNATURE,
  .c_compile_datetime = _STAI_NETWORK_COMPILE_DATETIME,
  .c_model_name = STAI_NETWORK_MODEL_NAME,
  .c_model_datetime = _STAI_NETWORK_DATETIME,
  .c_model_signature = 0x0,
  .runtime_version = STAI_INIT_VERSION(12, 0, 0),
  .tool_version = STAI_INIT_VERSION(4, 0, 0),
  .api_version = STAI_INIT_VERSION(1, 0, 0),
  .n_macc = STAI_NETWORK_MACC_NUM,
  .n_nodes = STAI_NETWORK_NODES_NUM,
  .flags = STAI_NETWORK_FLAGS,
  .n_inputs = STAI_NETWORK_IN_NUM,
  .n_outputs = STAI_NETWORK_OUT_NUM,
  .n_activations = STAI_NETWORK_ACTIVATIONS_NUM,
  .n_weights = STAI_NETWORK_WEIGHTS_NUM,
  .n_states = STAI_NETWORK_STATES_NUM,
  .inputs = (stai_tensor[STAI_NETWORK_IN_NUM]) {
    STAI_INIT_TENSOR(
      STAI_NETWORK_IN_1_NAME,
      STAI_NETWORK_IN_1_FLAGS,
      STAI_NETWORK_IN_1_FORMAT,
      STAI_NETWORK_IN_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 4, 1, 48, 48, 3),
      STAI_DECLARE_ARRAY(float, 1, 0.01865844801068306f),
      STAI_DECLARE_ARRAY(int16_t, 1, -14)),
    },
    .outputs = (stai_tensor[STAI_NETWORK_OUT_NUM]) {
    STAI_INIT_TENSOR(
      STAI_NETWORK_OUT_1_NAME,
      STAI_NETWORK_OUT_1_FLAGS,
      STAI_NETWORK_OUT_1_FORMAT,
      STAI_NETWORK_OUT_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 2, 1, 5),
      STAI_DECLARE_ARRAY(float, 1, 0.00390625f),
      STAI_DECLARE_ARRAY(int16_t, 1, -128)),
    },
  .activations = (stai_tensor[STAI_NETWORK_ACTIVATIONS_NUM]) {
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_ACTIVATION_1_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_ACTIVATION_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 36496),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    },
  .weights = (stai_tensor[STAI_NETWORK_WEIGHTS_NUM]) {
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_1_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 432),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_2_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_2_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 64),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_3_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_3_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 144),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_4_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_4_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 64),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_5_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_5_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 128),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_6_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_6_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 32),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_7_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_7_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 256),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_8_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_8_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 128),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_9_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_9_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 288),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_10_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_10_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 128),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_11_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_11_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 512),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_12_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_12_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 64),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_13_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_13_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 1024),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_14_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_14_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 256),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_15_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_15_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 576),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_16_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_16_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 256),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_17_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_17_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 1024),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_18_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_18_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 64),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_19_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_19_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 1536),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_20_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_20_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 384),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_21_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_21_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 864),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_22_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_22_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 384),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_23_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_23_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 2304),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_24_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_24_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 96),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_25_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_25_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 3456),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_26_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_26_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 576),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_27_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_27_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 1296),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_28_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_28_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 576),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_29_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_29_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 3456),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_30_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_30_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 96),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_31_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_31_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 3456),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_32_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_32_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 576),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_33_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_33_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 1296),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_34_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_34_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 576),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_35_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_35_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 5760),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_36_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_36_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 160),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_37_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_37_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 5120),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_38_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_38_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 512),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_39_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_39_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 8192),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_40_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_40_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 256),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_41_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_41_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 320),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_42_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_42_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 20),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    },

  .states = NULL
};
#endif

#define _STAI_CONTEXT_ACQUIRE(_net_ctx, _net_handle) \
  _stai_network_context* _net_ctx = (_stai_network_context*)(_net_handle); \
  STAI_ASSERT(_net_ctx != NULL) \
  _STAI_SET_ERROR(_net_ctx, _net_ctx->_magic != STAI_MAGIC, \
                  STAI_ERROR_NETWORK_INVALID_CONTEXT_HANDLE, _net_ctx->_return_code)


/*****************************************************************************/
static
void _stai_network_check(_stai_network_context* net_ctx)
{
  stai_size idx;

// Check activations status
  for (idx=0; idx<STAI_NETWORK_ACTIVATIONS_NUM; idx++) {
    if (net_ctx->_activations[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_NETWORK_ACTIVATIONS_NUM) ? STAI_FLAG_ACTIVATIONS : STAI_FLAG_NONE;
// Check inputs status
  for (idx=0; idx<STAI_NETWORK_IN_NUM; idx++) {
    if (net_ctx->_inputs[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_NETWORK_IN_NUM) ? STAI_FLAG_INPUTS : STAI_FLAG_NONE;

  // Check outputs status
  for (idx=0; idx<STAI_NETWORK_OUT_NUM; idx++) {
    if (net_ctx->_outputs[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_NETWORK_OUT_NUM) ? STAI_FLAG_OUTPUTS : STAI_FLAG_NONE;

// Check weights status
  for (idx=0; idx<STAI_NETWORK_WEIGHTS_NUM; idx++) {
    if (net_ctx->_weights[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_NETWORK_WEIGHTS_NUM) ? STAI_FLAG_WEIGHTS : STAI_FLAG_NONE;
STAI_PRINT("  [_stai_network_check] flags: 0x%08x\n", net_ctx->_flags)
}


/*****************************************************************************/
STAI_API_ENTRY
stai_return_code stai_network_init(
  stai_network* network)
{
  /* Memory where to store internal context is provided by applications as a raw byte buffer */
  _stai_network_context* net_ctx = (_stai_network_context*)(network);
  net_ctx->_return_code = STAI_SUCCESS;
  STAI_PRINT("[Entering Network Init] network(%p) context_size(%d)\n", net_ctx, (int32_t)sizeof(_stai_network_context))

  _STAI_SET_ERROR(net_ctx, STAI_NETWORK_CONTEXT_SIZE != sizeof(_stai_network_context),
                 STAI_ERROR_NETWORK_INVALID_CONTEXT_SIZE, net_ctx->_return_code)

  {
    const _stai_network_context _network_context = {
      ._magic = STAI_MAGIC,
      ._signature = STAI_NETWORK_MODEL_SIGNATURE,
      ._flags = STAI_NETWORK_FLAGS,
      ._return_code = STAI_SUCCESS,
      ._callback = NULL,
      ._callback_cookie = NULL,
      ._activations = {
      (stai_ptr)g_network_activations_1
      },
      ._weights = {
      (stai_ptr)g_network_conv2d_0_weights_array,(stai_ptr)g_network_conv2d_0_bias_array,(stai_ptr)g_network_conv2d_1_weights_array,(stai_ptr)g_network_conv2d_1_bias_array,(stai_ptr)g_network_conv2d_2_weights_array,(stai_ptr)g_network_conv2d_2_bias_array,(stai_ptr)g_network_conv2d_3_weights_array,(stai_ptr)g_network_conv2d_3_bias_array,(stai_ptr)g_network_conv2d_4_weights_array,(stai_ptr)g_network_conv2d_4_bias_array,(stai_ptr)g_network_conv2d_5_weights_array,(stai_ptr)g_network_conv2d_5_bias_array,(stai_ptr)g_network_conv2d_6_weights_array,(stai_ptr)g_network_conv2d_6_bias_array,(stai_ptr)g_network_conv2d_7_weights_array,(stai_ptr)g_network_conv2d_7_bias_array,(stai_ptr)g_network_conv2d_8_weights_array,(stai_ptr)g_network_conv2d_8_bias_array,(stai_ptr)g_network_conv2d_10_weights_array,(stai_ptr)g_network_conv2d_10_bias_array,(stai_ptr)g_network_conv2d_11_weights_array,(stai_ptr)g_network_conv2d_11_bias_array,(stai_ptr)g_network_conv2d_12_weights_array,(stai_ptr)g_network_conv2d_12_bias_array,(stai_ptr)g_network_conv2d_13_weights_array,(stai_ptr)g_network_conv2d_13_bias_array,(stai_ptr)g_network_conv2d_14_weights_array,(stai_ptr)g_network_conv2d_14_bias_array,(stai_ptr)g_network_conv2d_15_weights_array,(stai_ptr)g_network_conv2d_15_bias_array,(stai_ptr)g_network_conv2d_17_weights_array,(stai_ptr)g_network_conv2d_17_bias_array,(stai_ptr)g_network_conv2d_18_weights_array,(stai_ptr)g_network_conv2d_18_bias_array,(stai_ptr)g_network_conv2d_19_weights_array,(stai_ptr)g_network_conv2d_19_bias_array,(stai_ptr)g_network_conv2d_20_weights_array,(stai_ptr)g_network_conv2d_20_bias_array,(stai_ptr)g_network_gemm_22_weights_array,(stai_ptr)g_network_gemm_22_bias_array,(stai_ptr)g_network_gemm_23_weights_array,(stai_ptr)g_network_gemm_23_bias_array
      },
      ._inputs = {
    NULL},
      ._outputs = {
    NULL},
    };

    // Deep copy of internal context to opaque buffer provided by app
    *net_ctx = _network_context;

    _stai_network_check(net_ctx);
  }

  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_deinit(
  stai_network* network)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  /*  Reset flags to initial state  */
  net_ctx->_flags = STAI_NETWORK_FLAGS;
  return net_ctx->_return_code;
}

/*****************************************************************************/



/* Int quant #0 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_5_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.05882875621318817f),
    AI_PACK_INTQ_ZP(4)))

/* Int quant #1 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_8_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.08892861753702164f),
    AI_PACK_INTQ_ZP(15)))

/* Int quant #2 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(eltwise_9_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.08892861753702164f),
    AI_PACK_INTQ_ZP(15)))

/* Int quant #3 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_12_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.058043282479047775f),
    AI_PACK_INTQ_ZP(-8)))

/* Int quant #4 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_15_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.07062222063541412f),
    AI_PACK_INTQ_ZP(-10)))

/* Int quant #5 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(eltwise_16_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.07062222063541412f),
    AI_PACK_INTQ_ZP(-10)))

/* Int quant #6 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_20_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #7 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(pool_21_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.010000655427575111f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #8 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(gemm_22_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.030107999220490456f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #9 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(gemm_22_weights_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 64,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.009650096297264099f, 0.044555868953466415f, 0.014072556048631668f, 0.015586156398057938f, 0.03266381472349167f, 0.00972932018339634f, 0.01193860825151205f, 0.031427618116140366f, 0.019443416967988014f, 0.032609570771455765f, 0.014076906256377697f, 0.018797187134623528f, 0.04026223346590996f, 0.022936725988984108f, 0.022090263664722443f, 0.013255481608211994f, 0.04823431745171547f, 0.008934784680604935f, 0.01836741529405117f, 0.017785558477044106f, 0.01084994524717331f, 0.019232291728258133f, 0.010885955765843391f, 0.018047550693154335f, 0.01884005218744278f, 0.011088036000728607f, 0.025874288752675056f, 0.01698881946504116f, 0.009957295842468739f, 0.020619608461856842f, 0.017413713037967682f, 0.04055764153599739f, 0.03867368772625923f, 0.012441799975931644f, 0.010444672778248787f, 0.017796948552131653f, 0.015869859606027603f, 0.04078102484345436f, 0.015609640628099442f, 0.028623610734939575f, 0.021260272711515427f, 0.012937081977725029f, 0.0434529185295105f, 0.01811264082789421f, 0.00977703370153904f, 0.024695826694369316f, 0.028134150430560112f, 0.018986960873007774f, 0.022968273609876633f, 0.03364051505923271f, 0.012274539098143578f, 0.017614929005503654f, 0.05358833819627762f, 0.014536306262016296f, 0.01282556913793087f, 0.044790513813495636f, 0.016449913382530212f, 0.01329447515308857f, 0.015877487137913704f, 0.00992975477129221f, 0.026245685294270515f, 0.01207825168967247f, 0.037508197128772736f, 0.02517024241387844f),
    AI_PACK_INTQ_ZP(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)))

/* Int quant #10 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(gemm_23_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.06221528351306915f),
    AI_PACK_INTQ_ZP(-25)))

/* Int quant #11 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(gemm_23_weights_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 5,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.002871161326766014f, 0.0022302509751170874f, 0.0021639287006109953f, 0.0020238361321389675f, 0.0016543061938136816f),
    AI_PACK_INTQ_ZP(0, 0, 0, 0, 0)))



/* Array#0 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_5_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 2304, AI_STATIC)

/* Array#1 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_8_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 2304, AI_STATIC)

/* Array#2 */
AI_ARRAY_OBJ_DECLARE(
  eltwise_9_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 2304, AI_STATIC)

/* Array#3 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_12_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 864, AI_STATIC)

/* Array#4 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_15_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 864, AI_STATIC)

/* Array#5 */
AI_ARRAY_OBJ_DECLARE(
  eltwise_16_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 864, AI_STATIC)

/* Array#6 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_20_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 4608, AI_STATIC)

/* Array#7 */
AI_ARRAY_OBJ_DECLARE(
  pool_21_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 128, AI_STATIC)

/* Array#8 */
AI_ARRAY_OBJ_DECLARE(
  gemm_22_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 64, AI_STATIC)

/* Array#9 */
AI_ARRAY_OBJ_DECLARE(
  gemm_22_weights_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 8192, AI_STATIC)

/* Array#10 */
AI_ARRAY_OBJ_DECLARE(
  gemm_22_bias_array, AI_ARRAY_FORMAT_S32,
  NULL, NULL, 64, AI_STATIC)

/* Array#11 */
AI_ARRAY_OBJ_DECLARE(
  gemm_22_scratch0_array, AI_ARRAY_FORMAT_S16,
  NULL, NULL, 448, AI_STATIC)

/* Array#12 */
AI_ARRAY_OBJ_DECLARE(
  gemm_23_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 5, AI_STATIC)

/* Array#13 */
AI_ARRAY_OBJ_DECLARE(
  gemm_23_weights_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 320, AI_STATIC)

/* Array#14 */
AI_ARRAY_OBJ_DECLARE(
  gemm_23_bias_array, AI_ARRAY_FORMAT_S32,
  NULL, NULL, 5, AI_STATIC)

/* Array#15 */
AI_ARRAY_OBJ_DECLARE(
  gemm_23_scratch0_array, AI_ARRAY_FORMAT_S16,
  NULL, NULL, 89, AI_STATIC)



/* Tensor #0 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_5_output, AI_STATIC,
  66, 0x1,
  AI_SHAPE_INIT(4, 1, 16, 12, 12), AI_STRIDE_INIT(4, 1, 1, 16, 192),
  1, &conv2d_5_output_array, &conv2d_5_output_array_intq)

/* Tensor #1 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_8_output, AI_STATIC,
  79, 0x1,
  AI_SHAPE_INIT(4, 1, 16, 12, 12), AI_STRIDE_INIT(4, 1, 1, 16, 192),
  1, &conv2d_8_output_array, &conv2d_8_output_array_intq)

/* Tensor #2 */
AI_TENSOR_OBJ_DECLARE(
  eltwise_9_output, AI_STATIC,
  83, 0x1,
  AI_SHAPE_INIT(4, 1, 16, 12, 12), AI_STRIDE_INIT(4, 1, 1, 16, 192),
  1, &eltwise_9_output_array, &eltwise_9_output_array_intq)

/* Tensor #3 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_12_output, AI_STATIC,
  14, 0x1,
  AI_SHAPE_INIT(4, 1, 24, 6, 6), AI_STRIDE_INIT(4, 1, 1, 24, 144),
  1, &conv2d_12_output_array, &conv2d_12_output_array_intq)

/* Tensor #4 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_15_output, AI_STATIC,
  27, 0x1,
  AI_SHAPE_INIT(4, 1, 24, 6, 6), AI_STRIDE_INIT(4, 1, 1, 24, 144),
  1, &conv2d_15_output_array, &conv2d_15_output_array_intq)

/* Tensor #5 */
AI_TENSOR_OBJ_DECLARE(
  eltwise_16_output, AI_STATIC,
  82, 0x1,
  AI_SHAPE_INIT(4, 1, 24, 6, 6), AI_STRIDE_INIT(4, 1, 1, 24, 144),
  1, &eltwise_16_output_array, &eltwise_16_output_array_intq)

/* Tensor #6 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_20_output, AI_STATIC,
  49, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 6, 6), AI_STRIDE_INIT(4, 1, 1, 128, 768),
  1, &conv2d_20_output_array, &conv2d_20_output_array_intq)

/* Tensor #7 */
AI_TENSOR_OBJ_DECLARE(
  pool_21_output, AI_STATIC,
  94, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 1), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &pool_21_output_array, &pool_21_output_array_intq)

/* Tensor #8 */
AI_TENSOR_OBJ_DECLARE(
  gemm_22_bias, AI_STATIC,
  84, 0x0,
  AI_SHAPE_INIT(4, 1, 64, 1, 1), AI_STRIDE_INIT(4, 4, 4, 256, 256),
  1, &gemm_22_bias_array, NULL)

/* Tensor #9 */
AI_TENSOR_OBJ_DECLARE(
  gemm_22_output, AI_STATIC,
  85, 0x1,
  AI_SHAPE_INIT(4, 1, 64, 1, 1), AI_STRIDE_INIT(4, 1, 1, 64, 64),
  1, &gemm_22_output_array, &gemm_22_output_array_intq)

/* Tensor #10 */
AI_TENSOR_OBJ_DECLARE(
  gemm_22_scratch0, AI_STATIC,
  86, 0x0,
  AI_SHAPE_INIT(4, 1, 448, 1, 1), AI_STRIDE_INIT(4, 2, 2, 896, 896),
  1, &gemm_22_scratch0_array, NULL)

/* Tensor #11 */
AI_TENSOR_OBJ_DECLARE(
  gemm_22_weights, AI_STATIC,
  87, 0x1,
  AI_SHAPE_INIT(4, 128, 64, 1, 1), AI_STRIDE_INIT(4, 1, 128, 8192, 8192),
  1, &gemm_22_weights_array, &gemm_22_weights_array_intq)

/* Tensor #12 */
AI_TENSOR_OBJ_DECLARE(
  gemm_23_bias, AI_STATIC,
  88, 0x0,
  AI_SHAPE_INIT(4, 1, 5, 1, 1), AI_STRIDE_INIT(4, 4, 4, 20, 20),
  1, &gemm_23_bias_array, NULL)

/* Tensor #13 */
AI_TENSOR_OBJ_DECLARE(
  gemm_23_output, AI_STATIC,
  89, 0x1,
  AI_SHAPE_INIT(4, 1, 5, 1, 1), AI_STRIDE_INIT(4, 1, 1, 5, 5),
  1, &gemm_23_output_array, &gemm_23_output_array_intq)

/* Tensor #14 */
AI_TENSOR_OBJ_DECLARE(
  gemm_23_scratch0, AI_STATIC,
  90, 0x0,
  AI_SHAPE_INIT(4, 1, 89, 1, 1), AI_STRIDE_INIT(4, 2, 2, 178, 178),
  1, &gemm_23_scratch0_array, NULL)

/* Tensor #15 */
AI_TENSOR_OBJ_DECLARE(
  gemm_23_weights, AI_STATIC,
  91, 0x1,
  AI_SHAPE_INIT(4, 64, 5, 1, 1), AI_STRIDE_INIT(4, 1, 64, 320, 320),
  1, &gemm_23_weights_array, &gemm_23_weights_array_intq)


AI_TENSOR_CHAIN_OBJ_DECLARE(
  eltwise_9_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &conv2d_5_output, &conv2d_8_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &eltwise_9_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  eltwise_9_layer, 9,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &eltwise_9_chain,
  NULL, &eltwise_9_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  eltwise_16_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &conv2d_12_output, &conv2d_15_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &eltwise_16_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  eltwise_16_layer, 16,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &eltwise_16_chain,
  NULL, &eltwise_16_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  pool_21_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_20_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &pool_21_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  pool_21_layer, 21,
  POOL_TYPE, 0x0, NULL,
  pool, forward_ap_integer_INT8,
  &pool_21_chain,
  NULL, &pool_21_layer, AI_STATIC, 
  .pool_size = AI_SHAPE_2D_INIT(6, 6), 
  .pool_stride = AI_SHAPE_2D_INIT(6, 6), 
  .pool_pad = AI_SHAPE_INIT(4, 0, 0, 0, 0), 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  gemm_22_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &pool_21_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &gemm_22_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &gemm_22_weights, &gemm_22_bias),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &gemm_22_scratch0)
)

AI_LAYER_OBJ_DECLARE(
  gemm_22_layer, 22,
  DENSE_TYPE, 0x0, NULL,
  dense, forward_dense_integer_SSSA_ch,
  &gemm_22_chain,
  NULL, &gemm_22_layer, AI_STATIC, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  gemm_23_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &gemm_22_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &gemm_23_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &gemm_23_weights, &gemm_23_bias),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &gemm_23_scratch0)
)

AI_LAYER_OBJ_DECLARE(
  gemm_23_layer, 23,
  DENSE_TYPE, 0x0, NULL,
  dense, forward_dense_integer_SSSA_ch,
  &gemm_23_chain,
  NULL, &gemm_23_layer, AI_STATIC, 
)
/**  Hybrid layers declarations section  *************************************/
void forward_lite_eltwise_integer_INT8_eltwise_9(_stai_network_context* net_ctx)
{
  conv2d_5_output_array.data = AI_PTR(net_ctx->_activations[0] + 25152);
  conv2d_5_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 25152);
  conv2d_8_output_array.data = AI_PTR(net_ctx->_activations[0] + 11648);
  conv2d_8_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 11648);
  eltwise_9_output_array.data = AI_PTR(net_ctx->_activations[0] + 25152);
  eltwise_9_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 25152);
  _STAI_NETWORK_EVENT_NODE_START_CB(9, 2, { conv2d_5_output.data->data,conv2d_8_output.data->data});
  forward_eltwise_integer_INT8(&eltwise_9_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(9, 1, { eltwise_9_output.data->data});
}
void forward_lite_eltwise_integer_INT8_eltwise_16(_stai_network_context* net_ctx)
{
  conv2d_12_output_array.data = AI_PTR(net_ctx->_activations[0] + 26592);
  conv2d_12_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 26592);
  conv2d_15_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  conv2d_15_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  eltwise_16_output_array.data = AI_PTR(net_ctx->_activations[0] + 864);
  eltwise_16_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 864);
  _STAI_NETWORK_EVENT_NODE_START_CB(16, 2, { conv2d_12_output.data->data,conv2d_15_output.data->data});
  forward_eltwise_integer_INT8(&eltwise_16_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(16, 1, { eltwise_16_output.data->data});
}
void forward_lite_ap_integer_INT8_pool_21(_stai_network_context* net_ctx)
{
  conv2d_20_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  conv2d_20_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  pool_21_output_array.data = AI_PTR(net_ctx->_activations[0] + 4608);
  pool_21_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 4608);
  _STAI_NETWORK_EVENT_NODE_START_CB(21, 1, { conv2d_20_output.data->data});
  forward_ap_integer_INT8(&pool_21_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(21, 1, { pool_21_output.data->data});
}
void forward_lite_dense_integer_SSSA_ch_gemm_22(_stai_network_context* net_ctx)
{
  pool_21_output_array.data = AI_PTR(net_ctx->_activations[0] + 4608);
  pool_21_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 4608);
  gemm_22_weights_array.data = AI_PTR(net_ctx->_weights[38] + 0);
  gemm_22_weights_array.data_start = AI_PTR(net_ctx->_weights[38] + 0);
  gemm_22_bias_array.data = AI_PTR(net_ctx->_weights[39] + 0);
  gemm_22_bias_array.data_start = AI_PTR(net_ctx->_weights[39] + 0);
  gemm_22_scratch0_array.data = AI_PTR(net_ctx->_activations[0] + 27456);
  gemm_22_scratch0_array.data_start = AI_PTR(net_ctx->_activations[0] + 27456);
  gemm_22_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  gemm_22_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  _STAI_NETWORK_EVENT_NODE_START_CB(22, 1, { pool_21_output.data->data});
  forward_dense_integer_SSSA_ch(&gemm_22_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(22, 1, { gemm_22_output.data->data});
}
void forward_lite_dense_integer_SSSA_ch_gemm_23(_stai_network_context* net_ctx)
{
  gemm_22_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  gemm_22_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  gemm_23_weights_array.data = AI_PTR(net_ctx->_weights[40] + 0);
  gemm_23_weights_array.data_start = AI_PTR(net_ctx->_weights[40] + 0);
  gemm_23_bias_array.data = AI_PTR(net_ctx->_weights[41] + 0);
  gemm_23_bias_array.data_start = AI_PTR(net_ctx->_weights[41] + 0);
  gemm_23_scratch0_array.data = AI_PTR(net_ctx->_activations[0] + 27456);
  gemm_23_scratch0_array.data_start = AI_PTR(net_ctx->_activations[0] + 27456);
  gemm_23_output_array.data = AI_PTR(net_ctx->_activations[0] + 64);
  gemm_23_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 64);
  _STAI_NETWORK_EVENT_NODE_START_CB(23, 1, { gemm_22_output.data->data});
  forward_dense_integer_SSSA_ch(&gemm_23_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(23, 1, { gemm_23_output.data->data});
}

/*****************************************************************************/


static const ai_u16 conv2d_0_t_in_0_shape_w_const_u16 = 48;
static const ai_u16 conv2d_0_t_out_0_shape_ch_const_u16 = 16;
static const ai_u16 conv2d_0_t_weight_0_shape_w_const_u16 = 3;
static const ai_i32 conv2d_0_l_pad_W_0_const_s32 = 0;
static const ai_u16 conv2d_0_l_stride_0_const_u16 = 2;
static const ai_i8 conv2d_0_t_in_0_fmt_zero_const_s8 = -14;
static const ai_i8 conv2d_0_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_0_t_in_0_fmt_scale_const_f32 = 0.01865844801068306f;
static const ai_float conv2d_0_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.005220107268542051f, 0.004356861114501953f, 0.0020495038479566574f, 0.00658052833750844f, 0.007431927137076855f, 0.0030466606840491295f, 0.004643028136342764f, 0.0012552716070786119f, 0.0045193941332399845f, 0.00738113047555089f, 0.005820621270686388f, 0.004592487122863531f, 0.008488736115396023f, 0.003183878492563963f, 0.00512373261153698f, 0.006812035106122494f);
static const ai_layer_format_type conv2d_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 conv2d_0_t_out_0_shape_w_const_u16 = 24;

static const ai_i8 conv2d_1_pad_before_v_pad_constant_value_const_s8[] = LITE_ARRAY_VALUES(-128);
static const ai_i16 conv2d_1_pad_before_t_in_0_fmt_bitsize_const_s16 = 8;
static const ai_u32 conv2d_1_pad_before_t_in_0_shape_h_const_u32 = 24;

static const ai_u16 conv2d_1_t_in_0_shape_w_const_u16 = 26;
static const ai_u16 conv2d_1_t_in_0_shape_h_const_u16 = 26;
static const ai_u16 conv2d_1_t_in_0_shape_ch_const_u16 = 16;
static const ai_u16 conv2d_1_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_1_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_1_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_1_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_1_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_1_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_1_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.016698649153113365f, 0.011149575002491474f, 0.012847259640693665f, 0.006458842195570469f, 0.00986911728978157f, 0.00758156506344676f, 0.009010011330246925f, 0.008018708787858486f, 0.012680133804678917f, 0.007347255479544401f, 0.004757888149470091f, 0.009929774329066277f, 0.016205834224820137f, 0.007873639464378357f, 0.009647170081734657f, 0.01927879825234413f);
static const ai_u16 conv2d_1_t_out_0_shape_w_const_u16 = 24;
static const ai_u16 conv2d_1_t_out_0_shape_h_const_u16 = 24;

static const ai_u16 conv2d_2_t_in_0_shape_w_const_u16 = 24;
static const ai_u16 conv2d_2_t_in_0_shape_h_const_u16 = 24;
static const ai_u16 conv2d_2_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_2_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_2_t_in_0_shape_ch_const_u16 = 16;
static const ai_u16 conv2d_2_t_out_0_shape_ch_const_u16 = 8;
static const ai_i8 conv2d_2_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_2_t_out_0_fmt_zero_const_s8 = -10;
static const ai_float conv2d_2_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_2_t_out_0_fmt_scale_const_f32 = 0.07502362132072449f;
static const ai_float conv2d_2_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.00580180436372757f, 0.007766122929751873f, 0.004821992013603449f, 0.005805211141705513f, 0.00576429208740592f, 0.005617669317871332f, 0.006504547782242298f, 0.006392318289726973f);
static const ai_layer_format_type conv2d_2_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;

static const ai_u16 conv2d_3_t_in_0_shape_w_const_u16 = 24;
static const ai_u16 conv2d_3_t_in_0_shape_h_const_u16 = 24;
static const ai_u16 conv2d_3_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_3_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_3_t_in_0_shape_ch_const_u16 = 8;
static const ai_u16 conv2d_3_t_out_0_shape_ch_const_u16 = 32;
static const ai_i8 conv2d_3_t_in_0_fmt_zero_const_s8 = -10;
static const ai_i8 conv2d_3_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_3_t_in_0_fmt_scale_const_f32 = 0.07502362132072449f;
static const ai_float conv2d_3_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_3_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.005688500124961138f, 0.0030698261689394712f, 0.00544334901496768f, 0.0025118235498666763f, 0.007165161892771721f, 0.0030367865692824125f, 0.003604564582929015f, 0.002642982406541705f, 0.0031516477465629578f, 0.0037380980793386698f, 0.0049845254980027676f, 0.0027517559938132763f, 0.0024737047497183084f, 0.003148552030324936f, 0.003322307951748371f, 0.004124828148633242f, 0.0023399963974952698f, 0.0023915711790323257f, 0.004665806423872709f, 0.005483982618898153f, 0.005213726777583361f, 0.004023963585495949f, 0.002702222438529134f, 0.004440526477992535f, 0.005319383926689625f, 0.003597410162910819f, 0.004068213049322367f, 0.002836716128513217f, 0.004249286372214556f, 0.002732909983024001f, 0.002373905386775732f, 0.0039731962606310844f);
static const ai_layer_format_type conv2d_3_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;

static const ai_i8 conv2d_4_pad_before_v_pad_constant_value_const_s8[] = LITE_ARRAY_VALUES(-128);
static const ai_i16 conv2d_4_pad_before_t_in_0_fmt_bitsize_const_s16 = 8;
static const ai_u32 conv2d_4_pad_before_t_in_0_shape_h_const_u32 = 24;

static const ai_u16 conv2d_4_t_in_0_shape_w_const_u16 = 26;
static const ai_u16 conv2d_4_t_in_0_shape_h_const_u16 = 26;
static const ai_u16 conv2d_4_t_in_0_shape_ch_const_u16 = 32;
static const ai_u16 conv2d_4_l_stride_1_const_u16 = 2;
static const ai_u16 conv2d_4_l_stride_0_const_u16 = 2;
static const ai_i8 conv2d_4_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_4_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_4_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_4_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_4_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.005103846080601215f, 0.007520950399339199f, 0.006706254556775093f, 0.011709915474057198f, 0.004127273336052895f, 0.006656409706920385f, 0.0043097445741295815f, 0.009038019925355911f, 0.009500889107584953f, 0.009124306961894035f, 0.005876173730939627f, 0.007349393796175718f, 0.009086049161851406f, 0.00311421905644238f, 0.010965866036713123f, 0.006897125858813524f, 0.006956338882446289f, 0.014346975833177567f, 0.0070720333606004715f, 0.004792323336005211f, 0.00602186843752861f, 0.006856007035821676f, 0.010896103456616402f, 0.004437122493982315f, 0.008554406464099884f, 0.00834987685084343f, 0.007168803364038467f, 0.008464017882943153f, 0.006857520435005426f, 0.007179721724241972f, 0.009089318104088306f, 0.005669068079441786f);
static const ai_u16 conv2d_4_t_out_0_shape_w_const_u16 = 12;
static const ai_u16 conv2d_4_t_out_0_shape_h_const_u16 = 12;

static const ai_u16 conv2d_5_t_in_0_shape_w_const_u16 = 12;
static const ai_u16 conv2d_5_t_in_0_shape_h_const_u16 = 12;
static const ai_u16 conv2d_5_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_5_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_5_t_in_0_shape_ch_const_u16 = 32;
static const ai_u16 conv2d_5_t_out_0_shape_ch_const_u16 = 16;
static const ai_i8 conv2d_5_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_5_t_out_0_fmt_zero_const_s8 = 4;
static const ai_float conv2d_5_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_5_t_out_0_fmt_scale_const_f32 = 0.05882875621318817f;
static const ai_float conv2d_5_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0035192654468119144f, 0.004599583335220814f, 0.004959721118211746f, 0.004143780097365379f, 0.00345100206322968f, 0.0039040890987962484f, 0.004393775947391987f, 0.00427890894934535f, 0.004356774967163801f, 0.004438183736056089f, 0.005352429114282131f, 0.0035031300503760576f, 0.0037692401092499495f, 0.004076119977980852f, 0.003705711802467704f, 0.004837436135858297f);
static const ai_layer_format_type conv2d_5_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;

static const ai_u16 conv2d_6_t_in_0_shape_w_const_u16 = 12;
static const ai_u16 conv2d_6_t_in_0_shape_h_const_u16 = 12;
static const ai_u16 conv2d_6_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_6_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_6_t_in_0_shape_ch_const_u16 = 16;
static const ai_u16 conv2d_6_t_out_0_shape_ch_const_u16 = 64;
static const ai_i8 conv2d_6_t_in_0_fmt_zero_const_s8 = 4;
static const ai_i8 conv2d_6_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_6_t_in_0_fmt_scale_const_f32 = 0.05882875621318817f;
static const ai_float conv2d_6_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_6_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0035087361466139555f, 0.002568428870290518f, 0.0025447343941777945f, 0.0036402326077222824f, 0.0028736512176692486f, 0.0031384665053337812f, 0.0035442435182631016f, 0.0034844912588596344f, 0.0022599792573601007f, 0.00439793337136507f, 0.0026102575939148664f, 0.0035813297145068645f, 0.004502273164689541f, 0.0025480452459305525f, 0.0036070055793970823f, 0.00186628894880414f, 0.002654601354151964f, 0.0022157204803079367f, 0.003055922221392393f, 0.003995307721197605f, 0.002559262327849865f, 0.002135697053745389f, 0.002072911011055112f, 0.003764635883271694f, 0.0021542974282056093f, 0.0035088902805000544f, 0.0032393066212534904f, 0.0034637451171875f, 0.0024558117147535086f, 0.003580282675102353f, 0.003073327476158738f, 0.0031322496943175793f, 0.0022626365534961224f, 0.0029348561074584723f, 0.0033933662343770266f, 0.002418746706098318f, 0.003490856382995844f, 0.0031756844837218523f, 0.0026087420992553234f, 0.00302825216203928f, 0.003848906373605132f, 0.003253587055951357f, 0.0027901893481612206f, 0.0036777586210519075f, 0.0028551083523780107f, 0.004036948084831238f, 0.0028598401695489883f, 0.0026658405549824238f, 0.0018450396601110697f, 0.0034230276942253113f, 0.002219907706603408f, 0.0025831947568804026f, 0.0029422035440802574f, 0.004259559791535139f, 0.00455976789817214f, 0.003522761631757021f, 0.003505605971440673f, 0.0018476004479452968f, 0.0016907763201743364f, 0.0022366654593497515f, 0.002640713471919298f, 0.0029285994824022055f, 0.0029194997623562813f, 0.002409421605989337f);
static const ai_layer_format_type conv2d_6_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;

static const ai_i8 conv2d_7_pad_before_v_pad_constant_value_const_s8[] = LITE_ARRAY_VALUES(-128);
static const ai_i16 conv2d_7_pad_before_t_in_0_fmt_bitsize_const_s16 = 8;
static const ai_u32 conv2d_7_pad_before_t_in_0_shape_h_const_u32 = 12;

static const ai_u16 conv2d_7_t_in_0_shape_w_const_u16 = 14;
static const ai_u16 conv2d_7_t_in_0_shape_h_const_u16 = 14;
static const ai_u16 conv2d_7_t_in_0_shape_ch_const_u16 = 64;
static const ai_u16 conv2d_7_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_7_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_7_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_7_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_7_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_7_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_7_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.007738097570836544f, 0.013176499865949154f, 0.008427193388342857f, 0.00715385377407074f, 0.00603064801543951f, 0.008767075836658478f, 0.011254614219069481f, 0.007229134906083345f, 0.013315249234437943f, 0.006641785614192486f, 0.01034281775355339f, 0.00387666211463511f, 0.009037635289132595f, 0.008758015930652618f, 0.0077453069388866425f, 0.008900240063667297f, 0.006990309339016676f, 0.007621390279382467f, 0.00573767488822341f, 0.010280577465891838f, 0.005331851076334715f, 0.008608388714492321f, 0.007989728823304176f, 0.005432581529021263f, 0.014086956158280373f, 0.01339408103376627f, 0.006265482399612665f, 0.007080439943820238f, 0.006072390358895063f, 0.006683285813778639f, 0.008327726274728775f, 0.006858527194708586f, 0.009613762609660625f, 0.0063085914589464664f, 0.006740483455359936f, 0.013118068687617779f, 0.005304873920977116f, 0.004016623832285404f, 0.01093804370611906f, 0.003086991375312209f, 0.006043156608939171f, 0.007380313239991665f, 0.006423382554203272f, 0.008177441544830799f, 0.01193570252507925f, 0.012619194574654102f, 0.0090299928560853f, 0.0055153206922113895f, 0.007117947563529015f, 0.010957046411931515f, 0.0091566052287817f, 0.017612719908356667f, 0.00628393841907382f, 0.006846569944173098f, 0.005881502293050289f, 0.008056980557739735f, 0.007941109128296375f, 0.01067303866147995f, 0.007433165330439806f, 0.0084698386490345f, 0.009766870178282261f, 0.0047320835292339325f, 0.01067589595913887f, 0.01092936098575592f);
static const ai_u16 conv2d_7_t_out_0_shape_w_const_u16 = 12;
static const ai_u16 conv2d_7_t_out_0_shape_h_const_u16 = 12;

static const ai_u16 conv2d_8_t_in_0_shape_w_const_u16 = 12;
static const ai_u16 conv2d_8_t_in_0_shape_h_const_u16 = 12;
static const ai_u16 conv2d_8_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_8_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_8_t_in_0_shape_ch_const_u16 = 64;
static const ai_u16 conv2d_8_t_out_0_shape_ch_const_u16 = 16;
static const ai_i8 conv2d_8_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_8_t_out_0_fmt_zero_const_s8 = 15;
static const ai_float conv2d_8_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_8_t_out_0_fmt_scale_const_f32 = 0.08892861753702164f;
static const ai_float conv2d_8_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0029545235447585583f, 0.0027304787654429674f, 0.003080077236518264f, 0.002727018902078271f, 0.003186512039974332f, 0.002684633247554302f, 0.00256815436296165f, 0.0023979030083864927f, 0.003073308616876602f, 0.0030902691651135683f, 0.0032867121044546366f, 0.003171385731548071f, 0.0032088314183056355f, 0.0027205587830394506f, 0.00231437711045146f, 0.003095714608207345f);
static const ai_layer_format_type conv2d_8_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;


static const ai_u16 conv2d_10_t_in_0_shape_w_const_u16 = 12;
static const ai_u16 conv2d_10_t_in_0_shape_h_const_u16 = 12;
static const ai_u16 conv2d_10_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_10_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_10_t_in_0_shape_ch_const_u16 = 16;
static const ai_u16 conv2d_10_t_out_0_shape_ch_const_u16 = 96;
static const ai_i8 conv2d_10_t_in_0_fmt_zero_const_s8 = 15;
static const ai_i8 conv2d_10_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_10_t_in_0_fmt_scale_const_f32 = 0.08892861753702164f;
static const ai_float conv2d_10_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_10_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0014375634491443634f, 0.002480969997122884f, 0.0028690253384411335f, 0.0028406227938830853f, 0.002599744126200676f, 0.0021912050433456898f, 0.0022494043223559856f, 0.0027918790001422167f, 0.0024202056229114532f, 0.002186632016673684f, 0.0020807792898267508f, 0.002005646238103509f, 0.0022819358855485916f, 0.002272116020321846f, 0.0027097580023109913f, 0.0029138708487153053f, 0.002687410917133093f, 0.001793858828023076f, 0.002661449834704399f, 0.0022012086119502783f, 0.0021663950756192207f, 0.002934458199888468f, 0.0021031119395047426f, 0.0019716820679605007f, 0.001774099189788103f, 0.0021870506461709738f, 0.002647436922416091f, 0.0026786429807543755f, 0.0028393480461090803f, 0.003298299852758646f, 0.001967287389561534f, 0.002512545557692647f, 0.003073979401960969f, 0.002200682647526264f, 0.0025131001602858305f, 0.0023974787909537554f, 0.002301811007782817f, 0.0028596760239452124f, 0.001877395436167717f, 0.0023774902801960707f, 0.002065638080239296f, 0.0020994902588427067f, 0.0032168684992939234f, 0.0018712406745180488f, 0.002349494956433773f, 0.0028591013979166746f, 0.002018772764131427f, 0.0016606954159215093f, 0.004517872352153063f, 0.0026888151187449694f, 0.0031071463599801064f, 0.0032750137615948915f, 0.002717457013204694f, 0.002228511031717062f, 0.0024800216779112816f, 0.002359984675422311f, 0.003162024775519967f, 0.0029180319979786873f, 0.0013255943777039647f, 0.001691920217126608f, 0.0023670089431107044f, 0.0026939455419778824f, 0.0021046758629381657f, 0.002697970252484083f, 0.0018652906874194741f, 0.0022297443356364965f, 0.0016702967695891857f, 0.002696412615478039f, 0.0017548275645822287f, 0.002954095834866166f, 0.002184121171012521f, 0.00213699066080153f, 0.002346007153391838f, 0.00278493226505816f, 0.0020031665917485952f, 0.0022882374469190836f, 0.0017350922571495175f, 0.0028023014310747385f, 0.0019781773444265127f, 0.0021445259917527437f, 0.0027163515333086252f, 0.0038228218909353018f, 0.0024013095535337925f, 0.001516972086392343f, 0.0029334938153624535f, 0.002376658609136939f, 0.0021705208346247673f, 0.0024380795657634735f, 0.0012781409313902259f, 0.0023382389917969704f, 0.002468791790306568f, 0.0016628253506496549f, 0.002521746326237917f, 0.002458455041050911f, 0.0022425735369324684f, 0.003008493222296238f);
static const ai_layer_format_type conv2d_10_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;

static const ai_i8 conv2d_11_pad_before_v_pad_constant_value_const_s8[] = LITE_ARRAY_VALUES(-128);
static const ai_i16 conv2d_11_pad_before_t_in_0_fmt_bitsize_const_s16 = 8;
static const ai_u32 conv2d_11_pad_before_t_in_0_shape_h_const_u32 = 12;

static const ai_u16 conv2d_11_t_in_0_shape_w_const_u16 = 14;
static const ai_u16 conv2d_11_t_in_0_shape_h_const_u16 = 14;
static const ai_u16 conv2d_11_t_in_0_shape_ch_const_u16 = 96;
static const ai_u16 conv2d_11_l_stride_1_const_u16 = 2;
static const ai_u16 conv2d_11_l_stride_0_const_u16 = 2;
static const ai_i8 conv2d_11_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_11_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_11_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_11_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_11_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.007770133670419455f, 0.00532058859243989f, 0.0035870359279215336f, 0.009080864489078522f, 0.005960298236459494f, 0.010053775273263454f, 0.004112367983907461f, 0.0038739636074751616f, 0.0059705618768930435f, 0.00455499580129981f, 0.004392145201563835f, 0.008446901105344296f, 0.005229735281318426f, 0.0055069634690880775f, 0.005881201010197401f, 0.004347430542111397f, 0.004826168064028025f, 0.007160023786127567f, 0.004295412451028824f, 0.007072714157402515f, 0.004374595358967781f, 0.0041124154813587666f, 0.010000850073993206f, 0.0060492767952382565f, 0.012099334970116615f, 0.006099609192460775f, 0.007041345350444317f, 0.00498048635199666f, 0.004825953394174576f, 0.004537524655461311f, 0.006530025042593479f, 0.007929310202598572f, 0.007486733142286539f, 0.005356424022465944f, 0.006934118922799826f, 0.008840534836053848f, 0.003575961571186781f, 0.005427260417491198f, 0.007358780596405268f, 0.0060597872361540794f, 0.0063148015178740025f, 0.0046236454509198666f, 0.00782762560993433f, 0.012701413594186306f, 0.00802291464060545f, 0.003994288854300976f, 0.004762714728713036f, 0.004612279124557972f, 0.004819832742214203f, 0.005302881356328726f, 0.00958764273673296f, 0.007525147870182991f, 0.007234298158437014f, 0.00581871485337615f, 0.004730955697596073f, 0.0060949791222810745f, 0.010543660260736942f, 0.0064217145554721355f, 0.00754959974437952f, 0.007219003513455391f, 0.007313571870326996f, 0.00897823367267847f, 0.004214064683765173f, 0.011362963356077671f, 0.009047038853168488f, 0.006697730626910925f, 0.011567668989300728f, 0.006498323753476143f, 0.0069353170692920685f, 0.005715528503060341f, 0.007229200564324856f, 0.005700650624930859f, 0.006147297099232674f, 0.0050725070759654045f, 0.007556101772934198f, 0.006033486686646938f, 0.00880875438451767f, 0.006337035913020372f, 0.010016968473792076f, 0.005830463953316212f, 0.005359196104109287f, 0.005101614166051149f, 0.005559442099183798f, 0.006780365947633982f, 0.0037695211358368397f, 0.006017155013978481f, 0.004792701918631792f, 0.003934016916900873f, 0.010298310779035091f, 0.005827851593494415f, 0.007482209708541632f, 0.009099635295569897f, 0.006329057272523642f, 0.0049269963055849075f, 0.0048184567131102085f, 0.006549499463289976f);
static const ai_u16 conv2d_11_t_out_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_11_t_out_0_shape_h_const_u16 = 6;

static const ai_u16 conv2d_12_t_in_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_12_t_in_0_shape_h_const_u16 = 6;
static const ai_u16 conv2d_12_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_12_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_12_t_in_0_shape_ch_const_u16 = 96;
static const ai_u16 conv2d_12_t_out_0_shape_ch_const_u16 = 24;
static const ai_i8 conv2d_12_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_12_t_out_0_fmt_zero_const_s8 = -8;
static const ai_float conv2d_12_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_12_t_out_0_fmt_scale_const_f32 = 0.058043282479047775f;
static const ai_float conv2d_12_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0014255488058552146f, 0.0025531977880746126f, 0.002529873512685299f, 0.001929986639879644f, 0.0027824786957353354f, 0.002284263726323843f, 0.002217310480773449f, 0.002830489771440625f, 0.0024556980933994055f, 0.0033462466672062874f, 0.0021481476724147797f, 0.0022771607618778944f, 0.0030719407368451357f, 0.0026319425087422132f, 0.0028605940751731396f, 0.002168627455830574f, 0.0017968069296330214f, 0.0018220175988972187f, 0.002847706899046898f, 0.003642762079834938f, 0.002275934675708413f, 0.003029926447197795f, 0.001603958779014647f, 0.002221585949882865f);
static const ai_layer_format_type conv2d_12_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;

static const ai_u16 conv2d_13_t_in_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_13_t_in_0_shape_h_const_u16 = 6;
static const ai_u16 conv2d_13_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_13_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_13_t_in_0_shape_ch_const_u16 = 24;
static const ai_u16 conv2d_13_t_out_0_shape_ch_const_u16 = 144;
static const ai_i8 conv2d_13_t_in_0_fmt_zero_const_s8 = -8;
static const ai_i8 conv2d_13_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_13_t_in_0_fmt_scale_const_f32 = 0.058043282479047775f;
static const ai_float conv2d_13_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_13_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.00446058064699173f, 0.0024786300491541624f, 0.0019056600285694003f, 0.002427708124741912f, 0.003857138566672802f, 0.0025963245425373316f, 0.00182777747977525f, 0.001934171305038035f, 0.0040049017407000065f, 0.0028156526386737823f, 0.0021828929893672466f, 0.0018783874111250043f, 0.0031633058097213507f, 0.0029036274645477533f, 0.002994788810610771f, 0.002332729520276189f, 0.0023758322931826115f, 0.0035096791107207537f, 0.0023312941193580627f, 0.0024422069545835257f, 0.001979193650186062f, 0.0027361668180674314f, 0.0032307535875588655f, 0.0031019141897559166f, 0.003273490583524108f, 0.0018150110263377428f, 0.001680157147347927f, 0.0018327966099604964f, 0.0021818599198013544f, 0.0024908105842769146f, 0.0023147042375057936f, 0.0023419454228132963f, 0.0028719608671963215f, 0.002143675461411476f, 0.002549506025388837f, 0.0021515802945941687f, 0.0017956807278096676f, 0.0016747091431170702f, 0.0020435608457773924f, 0.002261554589495063f, 0.001675214385613799f, 0.0028727129101753235f, 0.00276429345831275f, 0.002179059898480773f, 0.0031824817415326834f, 0.0024942592717707157f, 0.0035291097592562437f, 0.0022098871413618326f, 0.002499103080481291f, 0.002467096783220768f, 0.002392637310549617f, 0.0020340033806860447f, 0.002537972293794155f, 0.003286143532022834f, 0.0025015948340296745f, 0.0016191353788599372f, 0.00205599470064044f, 0.0021092414390295744f, 0.0026934545021504164f, 0.002667855005711317f, 0.0021957179997116327f, 0.0018487023189663887f, 0.002818832639604807f, 0.003194094868376851f, 0.0033914586529135704f, 0.0026588926557451487f, 0.0022766334004700184f, 0.0019111358560621738f, 0.00252738269045949f, 0.0024796815123409033f, 0.0029404363594949245f, 0.001899968134239316f, 0.0016835537971928716f, 0.002152950968593359f, 0.0019416388822719455f, 0.0030719228088855743f, 0.0018833023495972157f, 0.0028190487064421177f, 0.003411045763641596f, 0.0024094493128359318f, 0.0021471600048244f, 0.0023037379141896963f, 0.0021156284492462873f, 0.002192272339016199f, 0.004123952239751816f, 0.002945440588518977f, 0.0026449577417224646f, 0.0026634307578206062f, 0.0018418470863252878f, 0.0017666802741587162f, 0.0016218626406043768f, 0.0024913696106523275f, 0.0031595684122294188f, 0.001865193946287036f, 0.0029485069680958986f, 0.0026212604716420174f, 0.0030716490000486374f, 0.0020131440833210945f, 0.0031964241061359644f, 0.0019665705040097237f, 0.0029419732745736837f, 0.0027507604099810123f, 0.0027697414625436068f, 0.002031267387792468f, 0.00210897927172482f, 0.002386606764048338f, 0.0027243979275226593f, 0.0019122096709907055f, 0.0030710455030202866f, 0.0030600407626479864f, 0.001965739531442523f, 0.0017705661011859775f, 0.0025354153476655483f, 0.0023325495421886444f, 0.0026341660413891077f, 0.0021070518996566534f, 0.0030630656983703375f, 0.0032968183513730764f, 0.0031190072186291218f, 0.002068606438115239f, 0.0030773067846894264f, 0.002839230466634035f, 0.002741496777161956f, 0.0017955619841814041f, 0.0029041266534477472f, 0.002696549752727151f, 0.0030072135850787163f, 0.0023888719733804464f, 0.0016307082260027528f, 0.004033055156469345f, 0.0027996322605758905f, 0.0022362731397151947f, 0.0017385269748046994f, 0.0018066753400489688f, 0.0035557958763092756f, 0.002039114711806178f, 0.0024024739395827055f, 0.0019853266421705484f, 0.0027757701463997364f, 0.002291004406288266f, 0.0015576531877741218f, 0.002399892546236515f, 0.002822598908096552f, 0.0030102210585027933f);
static const ai_layer_format_type conv2d_13_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;

static const ai_i8 conv2d_14_pad_before_v_pad_constant_value_const_s8[] = LITE_ARRAY_VALUES(-128);
static const ai_i16 conv2d_14_pad_before_t_in_0_fmt_bitsize_const_s16 = 8;
static const ai_u32 conv2d_14_pad_before_t_in_0_shape_h_const_u32 = 6;

static const ai_u16 conv2d_14_t_in_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_14_t_in_0_shape_h_const_u16 = 8;
static const ai_u16 conv2d_14_t_in_0_shape_ch_const_u16 = 144;
static const ai_u16 conv2d_14_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_14_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_14_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_14_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_14_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_14_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_14_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.006490541622042656f, 0.008338861167430878f, 0.007519172038882971f, 0.00787365809082985f, 0.006432038731873035f, 0.0065416316501796246f, 0.01086119282990694f, 0.009741351939737797f, 0.0038253869861364365f, 0.010274252854287624f, 0.005278931464999914f, 0.007200372871011496f, 0.010562553070485592f, 0.003863415913656354f, 0.010786959901452065f, 0.00740430224686861f, 0.008853081613779068f, 0.007348147686570883f, 0.009003370068967342f, 0.004356377758085728f, 0.010284404270350933f, 0.00764224398881197f, 0.006457040552049875f, 0.007678579073399305f, 0.004509494174271822f, 0.0068830279633402824f, 0.006021010223776102f, 0.007988388650119305f, 0.00968671590089798f, 0.007392374332994223f, 0.004486554767936468f, 0.0073313526809215546f, 0.008686746470630169f, 0.00867709331214428f, 0.0060944887809455395f, 0.008146564476191998f, 0.00818179827183485f, 0.008579058572649956f, 0.011586757376790047f, 0.0033223051577806473f, 0.0070693399757146835f, 0.007570967078208923f, 0.007689612451940775f, 0.007945037446916103f, 0.007362536154687405f, 0.010743416845798492f, 0.007864770479500294f, 0.009264769963920116f, 0.005579664837568998f, 0.005878837313503027f, 0.007466088980436325f, 0.011991013772785664f, 0.008190982975065708f, 0.010695875622332096f, 0.00585485715419054f, 0.005098829045891762f, 0.008183387108147144f, 0.01029933337122202f, 0.010898194275796413f, 0.009955941699445248f, 0.007554246578365564f, 0.008171354420483112f, 0.0074547892436385155f, 0.007125483360141516f, 0.008897408843040466f, 0.004831662867218256f, 0.006225434597581625f, 0.0077178506180644035f, 0.013866444118320942f, 0.007620669901371002f, 0.007529920898377895f, 0.007850014604628086f, 0.006415938958525658f, 0.00829652976244688f, 0.008192803710699081f, 0.00869842991232872f, 0.009427255019545555f, 0.0077799241989851f, 0.011923028156161308f, 0.00812290795147419f, 0.009486834518611431f, 0.005640448071062565f, 0.007515379693359137f, 0.011419471353292465f, 0.006832269486039877f, 0.005733065772801638f, 0.012549158185720444f, 0.010718140751123428f, 0.015594986267387867f, 0.010516700334846973f, 0.00749628571793437f, 0.01134757325053215f, 0.006636700127273798f, 0.008192332461476326f, 0.005185575690120459f, 0.010057903826236725f, 0.007154211401939392f, 0.00994337722659111f, 0.006029748823493719f, 0.00882516149431467f, 0.010200576856732368f, 0.009724375791847706f, 0.00642396742478013f, 0.009705796837806702f, 0.008511868305504322f, 0.007302869111299515f, 0.009233192540705204f, 0.009950786828994751f, 0.007020201999694109f, 0.010232056491076946f, 0.009967251680791378f, 0.011429907754063606f, 0.007294790353626013f, 0.010986865498125553f, 0.005503675434738398f, 0.009374544955790043f, 0.007785686757415533f, 0.010132337920367718f, 0.00974799133837223f, 0.0060481415130198f, 0.006596263963729143f, 0.010821732692420483f, 0.006562358234077692f, 0.004721472971141338f, 0.006525079719722271f, 0.008711114525794983f, 0.004024043679237366f, 0.009460215456783772f, 0.009414504282176495f, 0.00910146813839674f, 0.006724331993609667f, 0.006370726972818375f, 0.005781069863587618f, 0.0076515525579452515f, 0.00835456233471632f, 0.007363063283264637f, 0.008803512901067734f, 0.008320635184645653f, 0.005100139882415533f, 0.0051677110604941845f, 0.014089252799749374f, 0.008638744242489338f, 0.010904368944466114f, 0.006699493154883385f);
static const ai_u16 conv2d_14_t_out_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_14_t_out_0_shape_h_const_u16 = 6;

static const ai_u16 conv2d_15_t_in_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_15_t_in_0_shape_h_const_u16 = 6;
static const ai_u16 conv2d_15_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_15_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_15_t_in_0_shape_ch_const_u16 = 144;
static const ai_u16 conv2d_15_t_out_0_shape_ch_const_u16 = 24;
static const ai_i8 conv2d_15_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_15_t_out_0_fmt_zero_const_s8 = -10;
static const ai_float conv2d_15_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_15_t_out_0_fmt_scale_const_f32 = 0.07062222063541412f;
static const ai_float conv2d_15_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.002068253932520747f, 0.0014894738560542464f, 0.0020469296723604202f, 0.0018513373797759414f, 0.0028328525368124247f, 0.002025322522968054f, 0.001875368063338101f, 0.00213235872797668f, 0.0018347995355725288f, 0.001728041679598391f, 0.0020946734584867954f, 0.001709155971184373f, 0.002056562341749668f, 0.002544804709032178f, 0.0019719970878213644f, 0.0018154081190004945f, 0.002197940368205309f, 0.0024820726830512285f, 0.0016848092200234532f, 0.0018395826919004321f, 0.0017520455876365304f, 0.0016429832903668284f, 0.0015835221856832504f, 0.0017497945809736848f);
static const ai_layer_format_type conv2d_15_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;


static const ai_u16 conv2d_17_t_in_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_17_t_in_0_shape_h_const_u16 = 6;
static const ai_u16 conv2d_17_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_17_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_17_t_in_0_shape_ch_const_u16 = 24;
static const ai_u16 conv2d_17_t_out_0_shape_ch_const_u16 = 144;
static const ai_i8 conv2d_17_t_in_0_fmt_zero_const_s8 = -10;
static const ai_i8 conv2d_17_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_17_t_in_0_fmt_scale_const_f32 = 0.07062222063541412f;
static const ai_float conv2d_17_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_17_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.003081965958699584f, 0.0026630728971213102f, 0.0022515770979225636f, 0.0023684620391577482f, 0.001259649288840592f, 0.002557812724262476f, 0.0018371845362707973f, 0.0023249213118106127f, 0.0017282265471294522f, 0.0013295940589159727f, 0.003235244657844305f, 0.0018392864149063826f, 0.002208783756941557f, 0.0017156921094283462f, 0.002296279650181532f, 0.00201743864454329f, 0.0019765999168157578f, 0.0021544117480516434f, 0.0016634424682706594f, 0.002931289141997695f, 0.0029621839057654142f, 0.0011966741876676679f, 0.00240333448164165f, 0.0021498871501535177f, 0.0014121836284175515f, 0.0018961026798933744f, 0.0020634783431887627f, 0.0022656952496618032f, 0.001963153248652816f, 0.0015893216477707028f, 0.0016153996111825109f, 0.0016669415635988116f, 0.0022997490596026182f, 0.002450278727337718f, 0.0020521474070847034f, 0.002331842202693224f, 0.0025126715190708637f, 0.0016119007486850023f, 0.0013116364134475589f, 0.001475185970775783f, 0.0024426719173789024f, 0.0024403079878538847f, 0.0016030126716941595f, 0.0014905782882124186f, 0.0024477785918861628f, 0.0012808673782274127f, 0.00250992295332253f, 0.0025665792636573315f, 0.0014377391198650002f, 0.002406767103821039f, 0.0021911340299993753f, 0.001359016401693225f, 0.0022465367801487446f, 0.002319326624274254f, 0.0016285189194604754f, 0.002169506624341011f, 0.002472453285008669f, 0.002243044087663293f, 0.002067563822492957f, 0.0020340930204838514f, 0.0022394093684852123f, 0.001903168740682304f, 0.0018186179222539067f, 0.0018737312639132142f, 0.002360331127420068f, 0.002871474949643016f, 0.001645945943892002f, 0.002367692068219185f, 0.0018762118415907025f, 0.0019131171284243464f, 0.0022155919577926397f, 0.002042436273768544f, 0.0023040897212922573f, 0.0020402069203555584f, 0.0022812646348029375f, 0.0018193689174950123f, 0.0016986222472041845f, 0.0023396725300699472f, 0.0031179492361843586f, 0.0018986457725986838f, 0.002105320105329156f, 0.0019347069319337606f, 0.0027128795627504587f, 0.0019158506765961647f, 0.002277571242302656f, 0.003805902786552906f, 0.002413878683000803f, 0.0019051146227866411f, 0.0022849387023597956f, 0.0019502296345308423f, 0.0019367391942068934f, 0.0017879069782793522f, 0.0016040257178246975f, 0.002537728054448962f, 0.0020032632164657116f, 0.0025356656406074762f, 0.0019708930049091578f, 0.0017233914695680141f, 0.002616765210404992f, 0.0018732068128883839f, 0.0017572693759575486f, 0.0017200179863721132f, 0.002262471942231059f, 0.0018244619714096189f, 0.0011077532544732094f, 0.003158772364258766f, 0.0021474447567015886f, 0.002308507915586233f, 0.0018728020368143916f, 0.002627820475026965f, 0.002557162893936038f, 0.002383631654083729f, 0.002349801594391465f, 0.002745284466072917f, 0.00216168281622231f, 0.002017172984778881f, 0.0018625895027071238f, 0.00244104559533298f, 0.0035719149746000767f, 0.0013562643434852362f, 0.0016361083835363388f, 0.0018738918006420135f, 0.0016466624801978469f, 0.002049127360805869f, 0.0019064933294430375f, 0.0016590339364483953f, 0.002626016503199935f, 0.00204574060626328f, 0.0019252607598900795f, 0.0023300445172935724f, 0.002391776069998741f, 0.001374835497699678f, 0.0013145360862836242f, 0.002164467703551054f, 0.0016650771722197533f, 0.00182683567982167f, 0.0019123300444334745f, 0.0026297681033611298f, 0.0026421896182000637f, 0.0017654256662353873f, 0.0019934752490371466f, 0.002576057566329837f, 0.0017108555184677243f, 0.0020336476154625416f);
static const ai_layer_format_type conv2d_17_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;

static const ai_i8 conv2d_18_pad_before_v_pad_constant_value_const_s8[] = LITE_ARRAY_VALUES(-128);
static const ai_i16 conv2d_18_pad_before_t_in_0_fmt_bitsize_const_s16 = 8;
static const ai_u32 conv2d_18_pad_before_t_in_0_shape_h_const_u32 = 6;

static const ai_u16 conv2d_18_t_in_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_18_t_in_0_shape_h_const_u16 = 8;
static const ai_u16 conv2d_18_t_in_0_shape_ch_const_u16 = 144;
static const ai_u16 conv2d_18_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_18_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_18_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_18_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_18_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_18_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_18_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.006405986845493317f, 0.006218010559678078f, 0.006413348484784365f, 0.005614683032035828f, 0.005773261655122042f, 0.008700497448444366f, 0.011821873486042023f, 0.007134752348065376f, 0.0077372160740196705f, 0.008573533035814762f, 0.00840859767049551f, 0.004558495245873928f, 0.009795102290809155f, 0.008306016214191914f, 0.006637184880673885f, 0.006043693516403437f, 0.008233599364757538f, 0.00642749946564436f, 0.007402801886200905f, 0.006257407832890749f, 0.0040823714807629585f, 0.01207173801958561f, 0.004780618008226156f, 0.006530089769512415f, 0.005115570034831762f, 0.009432828053832054f, 0.007227232679724693f, 0.00886759627610445f, 0.008041608147323132f, 0.008192217908799648f, 0.0076227192766964436f, 0.008722612634301186f, 0.00807778351008892f, 0.008077725768089294f, 0.0060044885613024235f, 0.0092329615727067f, 0.00785744097083807f, 0.009249421767890453f, 0.00558731984347105f, 0.00717242993414402f, 0.00711227348074317f, 0.004391863010823727f, 0.009947520680725574f, 0.010394338518381119f, 0.0077181365340948105f, 0.008809415623545647f, 0.010003836825489998f, 0.00951008964329958f, 0.009528839029371738f, 0.006505233701318502f, 0.009711191989481449f, 0.008990517817437649f, 0.0050863297656178474f, 0.0062386710196733475f, 0.006706528831273317f, 0.008783483877778053f, 0.003387064440175891f, 0.007044685073196888f, 0.00782072078436613f, 0.010159621015191078f, 0.006243887357413769f, 0.008149347268044949f, 0.007006714586168528f, 0.004627945367246866f, 0.006546368822455406f, 0.009432241320610046f, 0.0072635761462152f, 0.00842968374490738f, 0.007415919564664364f, 0.0066557773388922215f, 0.006229771301150322f, 0.008391882292926311f, 0.007044514175504446f, 0.006360332947224379f, 0.00674010394141078f, 0.00780321704223752f, 0.009516293182969093f, 0.011740981601178646f, 0.0054418728686869144f, 0.013473727740347385f, 0.007690264843404293f, 0.004555257502943277f, 0.004576770588755608f, 0.005116899497807026f, 0.007593447342514992f, 0.007653215434402227f, 0.005224480293691158f, 0.005938832648098469f, 0.0054289065301418304f, 0.007550954353064299f, 0.009290183894336224f, 0.008404146879911423f, 0.007384837605059147f, 0.0065559023059904575f, 0.007290066219866276f, 0.005764814559370279f, 0.010336299426853657f, 0.006694029550999403f, 0.006398126482963562f, 0.006391167175024748f, 0.01786724105477333f, 0.008847394026815891f, 0.007191007025539875f, 0.013222724199295044f, 0.011925381608307362f, 0.00786356907337904f, 0.006274885963648558f, 0.0051013026386499405f, 0.007420249283313751f, 0.007546673994511366f, 0.00593982171267271f, 0.00770582864060998f, 0.0046997955068945885f, 0.006464244797825813f, 0.007961765863001347f, 0.006860213354229927f, 0.00479894271120429f, 0.010340668261051178f, 0.004020398948341608f, 0.007214081473648548f, 0.008880170062184334f, 0.012153994292020798f, 0.006261575501412153f, 0.011354116722941399f, 0.008250868879258633f, 0.008941495791077614f, 0.006537959445267916f, 0.008742882870137691f, 0.006507087964564562f, 0.005545752588659525f, 0.00544606801122427f, 0.006669165566563606f, 0.011356504634022713f, 0.00914594903588295f, 0.00338687258772552f, 0.0050954874604940414f, 0.012593241408467293f, 0.009849581867456436f, 0.004563618451356888f, 0.0050291880033910275f, 0.0096949627622962f, 0.00937745813280344f, 0.006868717726320028f, 0.00658461544662714f);
static const ai_u16 conv2d_18_t_out_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_18_t_out_0_shape_h_const_u16 = 6;

static const ai_u16 conv2d_19_t_in_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_19_t_in_0_shape_h_const_u16 = 6;
static const ai_u16 conv2d_19_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_19_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_19_t_in_0_shape_ch_const_u16 = 144;
static const ai_u16 conv2d_19_t_out_0_shape_ch_const_u16 = 40;
static const ai_i8 conv2d_19_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_19_t_out_0_fmt_zero_const_s8 = -14;
static const ai_float conv2d_19_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_19_t_out_0_fmt_scale_const_f32 = 0.05598220229148865f;
static const ai_float conv2d_19_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0028485634829849005f, 0.0018768074223771691f, 0.0022493130527436733f, 0.0019078777404502034f, 0.0019641355611383915f, 0.0017770585836842656f, 0.0016521112993359566f, 0.0017931287875398993f, 0.0017986936727538705f, 0.0026799372863024473f, 0.0030907639302313328f, 0.0016099155182018876f, 0.001900642178952694f, 0.002165790181607008f, 0.0028058763127774f, 0.0018322140676900744f, 0.0020346695091575384f, 0.001903713564388454f, 0.001600487856194377f, 0.0018885013414546847f, 0.001731264521367848f, 0.0016657960368320346f, 0.002337389625608921f, 0.002181257354095578f, 0.0016221771948039532f, 0.001939405337907374f, 0.002853930229321122f, 0.001904039178043604f, 0.0017498990055173635f, 0.002867083065211773f, 0.0022246052976697683f, 0.0021006930619478226f, 0.002270310651510954f, 0.0015612691640853882f, 0.0015283726388588548f, 0.0023630517534911633f, 0.0022447810042649508f, 0.003456032369285822f, 0.0010639283573254943f, 0.0021608038805425167f);
static const ai_layer_format_type conv2d_19_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;

static const ai_u16 conv2d_20_t_in_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_20_t_in_0_shape_h_const_u16 = 6;
static const ai_u16 conv2d_20_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_20_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_20_t_in_0_shape_ch_const_u16 = 40;
static const ai_u16 conv2d_20_t_out_0_shape_ch_const_u16 = 128;
static const ai_i8 conv2d_20_t_in_0_fmt_zero_const_s8 = -14;
static const ai_i8 conv2d_20_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_20_t_in_0_fmt_scale_const_f32 = 0.05598220229148865f;
static const ai_float conv2d_20_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_20_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.001278916373848915f, 0.0031122006475925446f, 0.0018869908526539803f, 0.0019578891806304455f, 0.0018417311366647482f, 0.0009803124703466892f, 0.0012551204999908805f, 0.001415273523889482f, 0.0013638704549521208f, 0.001186211477033794f, 0.0010876492597162724f, 0.0014845054829493165f, 0.0014852170133963227f, 0.0012618022738024592f, 0.001386379823088646f, 0.001547737163491547f, 0.001068358076736331f, 0.0014029566664248705f, 0.0017628909554332495f, 0.0017779924673959613f, 0.001368868281133473f, 0.0011979819973930717f, 0.001316300593316555f, 0.001834432128816843f, 0.0015513398684561253f, 0.0011282088235020638f, 0.001451852498576045f, 0.001519925775937736f, 0.0013600998790934682f, 0.0017939943354576826f, 0.0011650208616629243f, 0.0012782186968252063f, 0.0016368447104468942f, 0.0017137426184490323f, 0.001318588387221098f, 0.0009772460907697678f, 0.00117248494643718f, 0.0010660778498277068f, 0.0013570954324677587f, 0.0013304866151884198f, 0.0016165057895705104f, 0.0012746145948767662f, 0.0008857254288159311f, 0.0019333872478455305f, 0.0005993302329443395f, 0.0014391408767551184f, 0.0017025400884449482f, 0.0016031274572014809f, 0.001962261274456978f, 0.00140091881621629f, 0.0015687504783272743f, 0.001774694537743926f, 0.0012729197042062879f, 0.0008994964300654829f, 0.0012810463085770607f, 0.0013802736066281796f, 0.0010334275430068374f, 0.001185562927275896f, 0.0017284017521888018f, 0.0013781654415652156f, 0.0017336622113361955f, 0.001834807568229735f, 0.001395511208102107f, 0.0011745347874239087f, 0.001715310849249363f, 0.0014179362915456295f, 0.0011921866098418832f, 0.0019336933037266135f, 0.0011985445162281394f, 0.0019584251567721367f, 0.0012514388654381037f, 0.0019758702255785465f, 0.0011355505557730794f, 0.0014002807438373566f, 0.0008797753835096955f, 0.0011910288594663143f, 0.0014605928445234895f, 0.0016985744005069137f, 0.0012443687301129103f, 0.0012497975258156657f, 0.0012548702070489526f, 0.0012983178021386266f, 0.0016976988408714533f, 0.0015174512518569827f, 0.001184639404527843f, 0.0015152099076658487f, 0.0011685347417369485f, 0.0014754506992176175f, 0.0011434273328632116f, 0.0009903940372169018f, 0.0016180315287783742f, 0.001521356520242989f, 0.0009662316297180951f, 0.0011197433341294527f, 0.0014066844014450908f, 0.0017692705150693655f, 0.001584962592460215f, 0.000991406268440187f, 0.0015342540573328733f, 0.001999541185796261f, 0.0017421261873096228f, 0.0013325497275218368f, 0.0017316269222646952f, 0.0011795118916779757f, 0.0013495226157829165f, 0.0012915253173559904f, 0.0011230520904064178f, 0.002020614454522729f, 0.0010579847730696201f, 0.0014724400825798512f, 0.0020556054078042507f, 0.0010223665740340948f, 0.0013918866170570254f, 0.001620383351109922f, 0.0023017849307507277f, 0.0013505796669051051f, 0.0015552156837657094f, 0.0017870818264782429f, 0.001885332865640521f, 0.0013405055506154895f, 0.0013344701146706939f, 0.0013018451863899827f, 0.0019200594397261739f, 0.0013845565263181925f, 0.0012479746947064996f, 0.004374758340418339f, 0.00098452961537987f, 0.0021318208891898394f);
static const ai_layer_format_type conv2d_20_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;




static const ai_u32 nl_24_t_in_0_shape_ch_prod_const_u32 = 5;
STAI_API_ENTRY
stai_return_code stai_network_run(
  stai_network* network,
  const stai_run_mode mode)
{
   STAI_UNUSED(mode)
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_ACTIVATIONS) != STAI_FLAG_ACTIVATIONS,
        STAI_ERROR_NETWORK_INVALID_ACTIVATIONS_PTR, net_ctx->_return_code)

  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_INPUTS) != STAI_FLAG_INPUTS,
                  STAI_ERROR_NETWORK_INVALID_IN_PTR, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_OUTPUTS) != STAI_FLAG_OUTPUTS,
                  STAI_ERROR_NETWORK_INVALID_OUT_PTR, net_ctx->_return_code)

  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_WEIGHTS) != STAI_FLAG_WEIGHTS,
                  STAI_ERROR_NETWORK_INVALID_WEIGHTS_PTR, net_ctx->_return_code)


  /* LITE_KERNEL_SECTION BEGIN conv2d_0 */
  {
      const ai_i8* conv2d_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_inputs[0] + 0);
    const ai_i8* conv2d_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 0);
    const ai_i32* conv2d_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[1] + 0);
    ai_i8* conv2d_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 6592);
    ai_i16* conv2d_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27456);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(0, 1, {(stai_ptr) conv2d_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_rgb_sssa8_ch(conv2d_0_t_in_0_ptr_const_s8, conv2d_0_t_in_0_shape_w_const_u16, conv2d_0_t_weight_0_ptr_const_s8, conv2d_0_t_out_0_shape_ch_const_u16, conv2d_0_t_weight_0_shape_w_const_u16, conv2d_0_l_pad_W_0_const_s32, conv2d_0_l_stride_0_const_u16, conv2d_0_t_weight_1_ptr_const_s32, conv2d_0_t_in_0_fmt_zero_const_s8, conv2d_0_t_out_0_fmt_zero_const_s8, conv2d_0_t_in_0_fmt_scale_const_f32, conv2d_0_t_out_0_fmt_scale_const_f32, conv2d_0_t_weight_0_fmt_scale_const_f32, conv2d_0_l_out_ch_format_const_layer_format_type, conv2d_0_t_out_0_ptr_s8, conv2d_0_t_out_0_shape_w_const_u16, 1196, conv2d_0_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(0, 1, {(stai_ptr) conv2d_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_0 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_1_pad_before */
  {
      const ai_ptr conv2d_1_pad_before_t_in_0_ptr_const_ptr = (ai_ptr)(net_ctx->_activations[0] + 6592);
    ai_ptr conv2d_1_pad_before_t_out_0_ptr_ptr = (ai_ptr)(net_ctx->_activations[0] + 4992);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(1, 1, {(stai_ptr) conv2d_1_pad_before_t_in_0_ptr_const_ptr});
    
  forward_lite_pad_constant(conv2d_1_pad_before_t_in_0_ptr_const_ptr, conv2d_1_pad_before_t_out_0_ptr_ptr, (ai_handle)(conv2d_1_pad_before_v_pad_constant_value_const_s8), conv2d_1_pad_before_t_in_0_fmt_bitsize_const_s16, conv2d_1_pad_before_t_in_0_shape_h_const_u32, (ai_i32)(1), (ai_i32)(384), (ai_i32)(416), (ai_i32)(416), (ai_i32)(16), (ai_i32)(16));
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(1, 1, {(stai_ptr) conv2d_1_pad_before_t_out_0_ptr_ptr});
  }
  /* LITE_KERNEL_SECTION END conv2d_1_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_1 */
  {
      const ai_i8* conv2d_1_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 4992);
    const ai_i8* conv2d_1_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[2] + 0);
    const ai_i32* conv2d_1_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[3] + 0);
    ai_i8* conv2d_1_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 4608);
    ai_i16* conv2d_1_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27456);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(1, 1, {(stai_ptr) conv2d_1_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_sssa8_ch(conv2d_1_t_in_0_ptr_const_s8, conv2d_1_t_in_0_shape_w_const_u16, conv2d_1_t_in_0_shape_h_const_u16, conv2d_1_t_in_0_shape_ch_const_u16, conv2d_1_t_weight_0_ptr_const_s8, conv2d_1_l_stride_1_const_u16, conv2d_1_l_stride_0_const_u16, conv2d_1_t_weight_1_ptr_const_s32, conv2d_1_t_in_0_fmt_zero_const_s8, conv2d_1_t_out_0_fmt_zero_const_s8, conv2d_1_t_in_0_fmt_scale_const_f32, conv2d_1_t_out_0_fmt_scale_const_f32, conv2d_1_t_weight_0_fmt_scale_const_f32, conv2d_1_t_out_0_ptr_s8, conv2d_1_t_out_0_shape_w_const_u16, conv2d_1_t_out_0_shape_h_const_u16, 0, 593, conv2d_1_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(1, 1, {(stai_ptr) conv2d_1_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_1 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_2 */
  {
      const ai_i8* conv2d_2_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 4608);
    const ai_i8* conv2d_2_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[4] + 0);
    const ai_i32* conv2d_2_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[5] + 0);
    ai_i8* conv2d_2_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 4416);
    ai_i16* conv2d_2_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 28652);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(2, 1, {(stai_ptr) conv2d_2_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_2_t_in_0_ptr_const_s8, conv2d_2_t_in_0_shape_w_const_u16, conv2d_2_t_in_0_shape_h_const_u16, conv2d_2_l_stride_1_const_u16, conv2d_2_l_stride_0_const_u16, conv2d_2_t_in_0_shape_ch_const_u16, conv2d_2_t_weight_0_ptr_const_s8, conv2d_2_t_out_0_shape_ch_const_u16, conv2d_2_t_weight_1_ptr_const_s32, conv2d_2_t_in_0_fmt_zero_const_s8, conv2d_2_t_out_0_fmt_zero_const_s8, conv2d_2_t_in_0_fmt_scale_const_f32, conv2d_2_t_out_0_fmt_scale_const_f32, conv2d_2_t_weight_0_fmt_scale_const_f32, conv2d_2_l_out_ch_format_const_layer_format_type, conv2d_2_t_out_0_ptr_s8, 1, 144, conv2d_2_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(2, 1, {(stai_ptr) conv2d_2_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_2 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_3 */
  {
      const ai_i8* conv2d_3_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 4416);
    const ai_i8* conv2d_3_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[6] + 0);
    const ai_i32* conv2d_3_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[7] + 0);
    ai_i8* conv2d_3_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 9024);
    ai_i16* conv2d_3_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 28796);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(3, 1, {(stai_ptr) conv2d_3_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_3_t_in_0_ptr_const_s8, conv2d_3_t_in_0_shape_w_const_u16, conv2d_3_t_in_0_shape_h_const_u16, conv2d_3_l_stride_1_const_u16, conv2d_3_l_stride_0_const_u16, conv2d_3_t_in_0_shape_ch_const_u16, conv2d_3_t_weight_0_ptr_const_s8, conv2d_3_t_out_0_shape_ch_const_u16, conv2d_3_t_weight_1_ptr_const_s32, conv2d_3_t_in_0_fmt_zero_const_s8, conv2d_3_t_out_0_fmt_zero_const_s8, conv2d_3_t_in_0_fmt_scale_const_f32, conv2d_3_t_out_0_fmt_scale_const_f32, conv2d_3_t_weight_0_fmt_scale_const_f32, conv2d_3_l_out_ch_format_const_layer_format_type, conv2d_3_t_out_0_ptr_s8, 1, 352, conv2d_3_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(3, 1, {(stai_ptr) conv2d_3_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_3 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_4_pad_before */
  {
      const ai_ptr conv2d_4_pad_before_t_in_0_ptr_const_ptr = (ai_ptr)(net_ctx->_activations[0] + 9024);
    ai_ptr conv2d_4_pad_before_t_out_0_ptr_ptr = (ai_ptr)(net_ctx->_activations[0] + 5824);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(4, 1, {(stai_ptr) conv2d_4_pad_before_t_in_0_ptr_const_ptr});
    
  forward_lite_pad_constant(conv2d_4_pad_before_t_in_0_ptr_const_ptr, conv2d_4_pad_before_t_out_0_ptr_ptr, (ai_handle)(conv2d_4_pad_before_v_pad_constant_value_const_s8), conv2d_4_pad_before_t_in_0_fmt_bitsize_const_s16, conv2d_4_pad_before_t_in_0_shape_h_const_u32, (ai_i32)(1), (ai_i32)(768), (ai_i32)(0), (ai_i32)(1664), (ai_i32)(0), (ai_i32)(64));
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(4, 1, {(stai_ptr) conv2d_4_pad_before_t_out_0_ptr_ptr});
  }
  /* LITE_KERNEL_SECTION END conv2d_4_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_4 */
  {
      const ai_i8* conv2d_4_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 5824);
    const ai_i8* conv2d_4_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[8] + 0);
    const ai_i32* conv2d_4_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[9] + 0);
    ai_i8* conv2d_4_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 5440);
    ai_i16* conv2d_4_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27456);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(4, 1, {(stai_ptr) conv2d_4_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_sssa8_ch(conv2d_4_t_in_0_ptr_const_s8, conv2d_4_t_in_0_shape_w_const_u16, conv2d_4_t_in_0_shape_h_const_u16, conv2d_4_t_in_0_shape_ch_const_u16, conv2d_4_t_weight_0_ptr_const_s8, conv2d_4_l_stride_1_const_u16, conv2d_4_l_stride_0_const_u16, conv2d_4_t_weight_1_ptr_const_s32, conv2d_4_t_in_0_fmt_zero_const_s8, conv2d_4_t_out_0_fmt_zero_const_s8, conv2d_4_t_in_0_fmt_scale_const_f32, conv2d_4_t_out_0_fmt_scale_const_f32, conv2d_4_t_weight_0_fmt_scale_const_f32, conv2d_4_t_out_0_ptr_s8, conv2d_4_t_out_0_shape_w_const_u16, conv2d_4_t_out_0_shape_h_const_u16, 0, 1185, conv2d_4_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(4, 1, {(stai_ptr) conv2d_4_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_4 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_5 */
  {
      const ai_i8* conv2d_5_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 5440);
    const ai_i8* conv2d_5_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[10] + 0);
    const ai_i32* conv2d_5_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[11] + 0);
    ai_i8* conv2d_5_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 25152);
    ai_i16* conv2d_5_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 29148);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(5, 1, {(stai_ptr) conv2d_5_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_5_t_in_0_ptr_const_s8, conv2d_5_t_in_0_shape_w_const_u16, conv2d_5_t_in_0_shape_h_const_u16, conv2d_5_l_stride_1_const_u16, conv2d_5_l_stride_0_const_u16, conv2d_5_t_in_0_shape_ch_const_u16, conv2d_5_t_weight_0_ptr_const_s8, conv2d_5_t_out_0_shape_ch_const_u16, conv2d_5_t_weight_1_ptr_const_s32, conv2d_5_t_in_0_fmt_zero_const_s8, conv2d_5_t_out_0_fmt_zero_const_s8, conv2d_5_t_in_0_fmt_scale_const_f32, conv2d_5_t_out_0_fmt_scale_const_f32, conv2d_5_t_weight_0_fmt_scale_const_f32, conv2d_5_l_out_ch_format_const_layer_format_type, conv2d_5_t_out_0_ptr_s8, 1, 288, conv2d_5_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(5, 1, {(stai_ptr) conv2d_5_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_5 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_6 */
  {
      const ai_i8* conv2d_6_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 25152);
    const ai_i8* conv2d_6_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[12] + 0);
    const ai_i32* conv2d_6_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[13] + 0);
    ai_i8* conv2d_6_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 15936);
    ai_i16* conv2d_6_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 29436);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(6, 1, {(stai_ptr) conv2d_6_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_6_t_in_0_ptr_const_s8, conv2d_6_t_in_0_shape_w_const_u16, conv2d_6_t_in_0_shape_h_const_u16, conv2d_6_l_stride_1_const_u16, conv2d_6_l_stride_0_const_u16, conv2d_6_t_in_0_shape_ch_const_u16, conv2d_6_t_weight_0_ptr_const_s8, conv2d_6_t_out_0_shape_ch_const_u16, conv2d_6_t_weight_1_ptr_const_s32, conv2d_6_t_in_0_fmt_zero_const_s8, conv2d_6_t_out_0_fmt_zero_const_s8, conv2d_6_t_in_0_fmt_scale_const_f32, conv2d_6_t_out_0_fmt_scale_const_f32, conv2d_6_t_weight_0_fmt_scale_const_f32, conv2d_6_l_out_ch_format_const_layer_format_type, conv2d_6_t_out_0_ptr_s8, 1, 704, conv2d_6_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(6, 1, {(stai_ptr) conv2d_6_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_6 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_7_pad_before */
  {
      const ai_ptr conv2d_7_pad_before_t_in_0_ptr_const_ptr = (ai_ptr)(net_ctx->_activations[0] + 15936);
    ai_ptr conv2d_7_pad_before_t_out_0_ptr_ptr = (ai_ptr)(net_ctx->_activations[0] + 12608);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(7, 1, {(stai_ptr) conv2d_7_pad_before_t_in_0_ptr_const_ptr});
    
  forward_lite_pad_constant(conv2d_7_pad_before_t_in_0_ptr_const_ptr, conv2d_7_pad_before_t_out_0_ptr_ptr, (ai_handle)(conv2d_7_pad_before_v_pad_constant_value_const_s8), conv2d_7_pad_before_t_in_0_fmt_bitsize_const_s16, conv2d_7_pad_before_t_in_0_shape_h_const_u32, (ai_i32)(1), (ai_i32)(768), (ai_i32)(896), (ai_i32)(896), (ai_i32)(64), (ai_i32)(64));
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(7, 1, {(stai_ptr) conv2d_7_pad_before_t_out_0_ptr_ptr});
  }
  /* LITE_KERNEL_SECTION END conv2d_7_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_7 */
  {
      const ai_i8* conv2d_7_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 12608);
    const ai_i8* conv2d_7_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[14] + 0);
    const ai_i32* conv2d_7_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[15] + 0);
    ai_i8* conv2d_7_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 11840);
    ai_i16* conv2d_7_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27768);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(7, 1, {(stai_ptr) conv2d_7_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_sssa8_ch(conv2d_7_t_in_0_ptr_const_s8, conv2d_7_t_in_0_shape_w_const_u16, conv2d_7_t_in_0_shape_h_const_u16, conv2d_7_t_in_0_shape_ch_const_u16, conv2d_7_t_weight_0_ptr_const_s8, conv2d_7_l_stride_1_const_u16, conv2d_7_l_stride_0_const_u16, conv2d_7_t_weight_1_ptr_const_s32, conv2d_7_t_in_0_fmt_zero_const_s8, conv2d_7_t_out_0_fmt_zero_const_s8, conv2d_7_t_in_0_fmt_scale_const_f32, conv2d_7_t_out_0_fmt_scale_const_f32, conv2d_7_t_weight_0_fmt_scale_const_f32, conv2d_7_t_out_0_ptr_s8, conv2d_7_t_out_0_shape_w_const_u16, conv2d_7_t_out_0_shape_h_const_u16, 0, 2369, conv2d_7_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(7, 1, {(stai_ptr) conv2d_7_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_7 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_8 */
  {
      const ai_i8* conv2d_8_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 11840);
    const ai_i8* conv2d_8_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[16] + 0);
    const ai_i32* conv2d_8_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[17] + 0);
    ai_i8* conv2d_8_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 11648);
    ai_i16* conv2d_8_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 29724);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(8, 1, {(stai_ptr) conv2d_8_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_8_t_in_0_ptr_const_s8, conv2d_8_t_in_0_shape_w_const_u16, conv2d_8_t_in_0_shape_h_const_u16, conv2d_8_l_stride_1_const_u16, conv2d_8_l_stride_0_const_u16, conv2d_8_t_in_0_shape_ch_const_u16, conv2d_8_t_weight_0_ptr_const_s8, conv2d_8_t_out_0_shape_ch_const_u16, conv2d_8_t_weight_1_ptr_const_s32, conv2d_8_t_in_0_fmt_zero_const_s8, conv2d_8_t_out_0_fmt_zero_const_s8, conv2d_8_t_in_0_fmt_scale_const_f32, conv2d_8_t_out_0_fmt_scale_const_f32, conv2d_8_t_weight_0_fmt_scale_const_f32, conv2d_8_l_out_ch_format_const_layer_format_type, conv2d_8_t_out_0_ptr_s8, 1, 416, conv2d_8_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(8, 1, {(stai_ptr) conv2d_8_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_8 */
  /* LITE_KERNEL_SECTION BEGIN eltwise_9 */
  {
    
  forward_lite_eltwise_integer_INT8_eltwise_9(net_ctx);
  }
  /* LITE_KERNEL_SECTION END eltwise_9 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_10 */
  {
      const ai_i8* conv2d_10_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 25152);
    const ai_i8* conv2d_10_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[18] + 0);
    const ai_i32* conv2d_10_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[19] + 0);
    ai_i8* conv2d_10_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 12480);
    ai_i16* conv2d_10_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 30140);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(10, 1, {(stai_ptr) conv2d_10_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_10_t_in_0_ptr_const_s8, conv2d_10_t_in_0_shape_w_const_u16, conv2d_10_t_in_0_shape_h_const_u16, conv2d_10_l_stride_1_const_u16, conv2d_10_l_stride_0_const_u16, conv2d_10_t_in_0_shape_ch_const_u16, conv2d_10_t_weight_0_ptr_const_s8, conv2d_10_t_out_0_shape_ch_const_u16, conv2d_10_t_weight_1_ptr_const_s32, conv2d_10_t_in_0_fmt_zero_const_s8, conv2d_10_t_out_0_fmt_zero_const_s8, conv2d_10_t_in_0_fmt_scale_const_f32, conv2d_10_t_out_0_fmt_scale_const_f32, conv2d_10_t_weight_0_fmt_scale_const_f32, conv2d_10_l_out_ch_format_const_layer_format_type, conv2d_10_t_out_0_ptr_s8, 1, 1024, conv2d_10_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(10, 1, {(stai_ptr) conv2d_10_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_10 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_11_pad_before */
  {
      const ai_ptr conv2d_11_pad_before_t_in_0_ptr_const_ptr = (ai_ptr)(net_ctx->_activations[0] + 12480);
    ai_ptr conv2d_11_pad_before_t_out_0_ptr_ptr = (ai_ptr)(net_ctx->_activations[0] + 7488);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(11, 1, {(stai_ptr) conv2d_11_pad_before_t_in_0_ptr_const_ptr});
    
  forward_lite_pad_constant(conv2d_11_pad_before_t_in_0_ptr_const_ptr, conv2d_11_pad_before_t_out_0_ptr_ptr, (ai_handle)(conv2d_11_pad_before_v_pad_constant_value_const_s8), conv2d_11_pad_before_t_in_0_fmt_bitsize_const_s16, conv2d_11_pad_before_t_in_0_shape_h_const_u32, (ai_i32)(1), (ai_i32)(1152), (ai_i32)(0), (ai_i32)(2688), (ai_i32)(0), (ai_i32)(192));
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(11, 1, {(stai_ptr) conv2d_11_pad_before_t_out_0_ptr_ptr});
  }
  /* LITE_KERNEL_SECTION END conv2d_11_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_11 */
  {
      const ai_i8* conv2d_11_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 7488);
    const ai_i8* conv2d_11_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[20] + 0);
    const ai_i32* conv2d_11_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[21] + 0);
    ai_i8* conv2d_11_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 4032);
    ai_i16* conv2d_11_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27608);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(11, 1, {(stai_ptr) conv2d_11_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_sssa8_ch(conv2d_11_t_in_0_ptr_const_s8, conv2d_11_t_in_0_shape_w_const_u16, conv2d_11_t_in_0_shape_h_const_u16, conv2d_11_t_in_0_shape_ch_const_u16, conv2d_11_t_weight_0_ptr_const_s8, conv2d_11_l_stride_1_const_u16, conv2d_11_l_stride_0_const_u16, conv2d_11_t_weight_1_ptr_const_s32, conv2d_11_t_in_0_fmt_zero_const_s8, conv2d_11_t_out_0_fmt_zero_const_s8, conv2d_11_t_in_0_fmt_scale_const_f32, conv2d_11_t_out_0_fmt_scale_const_f32, conv2d_11_t_weight_0_fmt_scale_const_f32, conv2d_11_t_out_0_ptr_s8, conv2d_11_t_out_0_shape_w_const_u16, conv2d_11_t_out_0_shape_h_const_u16, 0, 3553, conv2d_11_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(11, 1, {(stai_ptr) conv2d_11_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_11 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_12 */
  {
      const ai_i8* conv2d_12_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 4032);
    const ai_i8* conv2d_12_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[22] + 0);
    const ai_i32* conv2d_12_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[23] + 0);
    ai_i8* conv2d_12_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 26592);
    ai_i16* conv2d_12_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 30540);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(12, 1, {(stai_ptr) conv2d_12_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_12_t_in_0_ptr_const_s8, conv2d_12_t_in_0_shape_w_const_u16, conv2d_12_t_in_0_shape_h_const_u16, conv2d_12_l_stride_1_const_u16, conv2d_12_l_stride_0_const_u16, conv2d_12_t_in_0_shape_ch_const_u16, conv2d_12_t_weight_0_ptr_const_s8, conv2d_12_t_out_0_shape_ch_const_u16, conv2d_12_t_weight_1_ptr_const_s32, conv2d_12_t_in_0_fmt_zero_const_s8, conv2d_12_t_out_0_fmt_zero_const_s8, conv2d_12_t_in_0_fmt_scale_const_f32, conv2d_12_t_out_0_fmt_scale_const_f32, conv2d_12_t_weight_0_fmt_scale_const_f32, conv2d_12_l_out_ch_format_const_layer_format_type, conv2d_12_t_out_0_ptr_s8, 1, 624, conv2d_12_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(12, 1, {(stai_ptr) conv2d_12_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_12 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_13 */
  {
      const ai_i8* conv2d_13_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 26592);
    const ai_i8* conv2d_13_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[24] + 0);
    const ai_i32* conv2d_13_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[25] + 0);
    ai_i8* conv2d_13_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 4032);
    ai_i16* conv2d_13_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 29628);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(13, 1, {(stai_ptr) conv2d_13_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_13_t_in_0_ptr_const_s8, conv2d_13_t_in_0_shape_w_const_u16, conv2d_13_t_in_0_shape_h_const_u16, conv2d_13_l_stride_1_const_u16, conv2d_13_l_stride_0_const_u16, conv2d_13_t_in_0_shape_ch_const_u16, conv2d_13_t_weight_0_ptr_const_s8, conv2d_13_t_out_0_shape_ch_const_u16, conv2d_13_t_weight_1_ptr_const_s32, conv2d_13_t_in_0_fmt_zero_const_s8, conv2d_13_t_out_0_fmt_zero_const_s8, conv2d_13_t_in_0_fmt_scale_const_f32, conv2d_13_t_out_0_fmt_scale_const_f32, conv2d_13_t_weight_0_fmt_scale_const_f32, conv2d_13_l_out_ch_format_const_layer_format_type, conv2d_13_t_out_0_ptr_s8, 1, 1536, conv2d_13_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(13, 1, {(stai_ptr) conv2d_13_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_13 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_14_pad_before */
  {
      const ai_ptr conv2d_14_pad_before_t_in_0_ptr_const_ptr = (ai_ptr)(net_ctx->_activations[0] + 4032);
    ai_ptr conv2d_14_pad_before_t_out_0_ptr_ptr = (ai_ptr)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(14, 1, {(stai_ptr) conv2d_14_pad_before_t_in_0_ptr_const_ptr});
    
  forward_lite_pad_constant(conv2d_14_pad_before_t_in_0_ptr_const_ptr, conv2d_14_pad_before_t_out_0_ptr_ptr, (ai_handle)(conv2d_14_pad_before_v_pad_constant_value_const_s8), conv2d_14_pad_before_t_in_0_fmt_bitsize_const_s16, conv2d_14_pad_before_t_in_0_shape_h_const_u32, (ai_i32)(1), (ai_i32)(864), (ai_i32)(1152), (ai_i32)(1152), (ai_i32)(144), (ai_i32)(144));
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(14, 1, {(stai_ptr) conv2d_14_pad_before_t_out_0_ptr_ptr});
  }
  /* LITE_KERNEL_SECTION END conv2d_14_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_14 */
  {
      const ai_i8* conv2d_14_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 0);
    const ai_i8* conv2d_14_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[26] + 0);
    const ai_i32* conv2d_14_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[27] + 0);
    ai_i8* conv2d_14_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 9216);
    ai_i16* conv2d_14_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 31164);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(14, 1, {(stai_ptr) conv2d_14_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_sssa8_ch(conv2d_14_t_in_0_ptr_const_s8, conv2d_14_t_in_0_shape_w_const_u16, conv2d_14_t_in_0_shape_h_const_u16, conv2d_14_t_in_0_shape_ch_const_u16, conv2d_14_t_weight_0_ptr_const_s8, conv2d_14_l_stride_1_const_u16, conv2d_14_l_stride_0_const_u16, conv2d_14_t_weight_1_ptr_const_s32, conv2d_14_t_in_0_fmt_zero_const_s8, conv2d_14_t_out_0_fmt_zero_const_s8, conv2d_14_t_in_0_fmt_scale_const_f32, conv2d_14_t_out_0_fmt_scale_const_f32, conv2d_14_t_weight_0_fmt_scale_const_f32, conv2d_14_t_out_0_ptr_s8, conv2d_14_t_out_0_shape_w_const_u16, conv2d_14_t_out_0_shape_h_const_u16, 0, 5329, conv2d_14_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(14, 1, {(stai_ptr) conv2d_14_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_14 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_15 */
  {
      const ai_i8* conv2d_15_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 9216);
    const ai_i8* conv2d_15_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[28] + 0);
    const ai_i32* conv2d_15_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[29] + 0);
    ai_i8* conv2d_15_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 0);
    ai_i16* conv2d_15_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27456);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(15, 1, {(stai_ptr) conv2d_15_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_15_t_in_0_ptr_const_s8, conv2d_15_t_in_0_shape_w_const_u16, conv2d_15_t_in_0_shape_h_const_u16, conv2d_15_l_stride_1_const_u16, conv2d_15_l_stride_0_const_u16, conv2d_15_t_in_0_shape_ch_const_u16, conv2d_15_t_weight_0_ptr_const_s8, conv2d_15_t_out_0_shape_ch_const_u16, conv2d_15_t_weight_1_ptr_const_s32, conv2d_15_t_in_0_fmt_zero_const_s8, conv2d_15_t_out_0_fmt_zero_const_s8, conv2d_15_t_in_0_fmt_scale_const_f32, conv2d_15_t_out_0_fmt_scale_const_f32, conv2d_15_t_weight_0_fmt_scale_const_f32, conv2d_15_l_out_ch_format_const_layer_format_type, conv2d_15_t_out_0_ptr_s8, 1, 816, conv2d_15_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(15, 1, {(stai_ptr) conv2d_15_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_15 */
  /* LITE_KERNEL_SECTION BEGIN eltwise_16 */
  {
    
  forward_lite_eltwise_integer_INT8_eltwise_16(net_ctx);
  }
  /* LITE_KERNEL_SECTION END eltwise_16 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_17 */
  {
      const ai_i8* conv2d_17_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 864);
    const ai_i8* conv2d_17_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[30] + 0);
    const ai_i32* conv2d_17_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[31] + 0);
    ai_i8* conv2d_17_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1728);
    ai_i16* conv2d_17_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27456);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(17, 1, {(stai_ptr) conv2d_17_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_17_t_in_0_ptr_const_s8, conv2d_17_t_in_0_shape_w_const_u16, conv2d_17_t_in_0_shape_h_const_u16, conv2d_17_l_stride_1_const_u16, conv2d_17_l_stride_0_const_u16, conv2d_17_t_in_0_shape_ch_const_u16, conv2d_17_t_weight_0_ptr_const_s8, conv2d_17_t_out_0_shape_ch_const_u16, conv2d_17_t_weight_1_ptr_const_s32, conv2d_17_t_in_0_fmt_zero_const_s8, conv2d_17_t_out_0_fmt_zero_const_s8, conv2d_17_t_in_0_fmt_scale_const_f32, conv2d_17_t_out_0_fmt_scale_const_f32, conv2d_17_t_weight_0_fmt_scale_const_f32, conv2d_17_l_out_ch_format_const_layer_format_type, conv2d_17_t_out_0_ptr_s8, 1, 1536, conv2d_17_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(17, 1, {(stai_ptr) conv2d_17_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_17 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_18_pad_before */
  {
      const ai_ptr conv2d_18_pad_before_t_in_0_ptr_const_ptr = (ai_ptr)(net_ctx->_activations[0] + 1728);
    ai_ptr conv2d_18_pad_before_t_out_0_ptr_ptr = (ai_ptr)(net_ctx->_activations[0] + 6912);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(18, 1, {(stai_ptr) conv2d_18_pad_before_t_in_0_ptr_const_ptr});
    
  forward_lite_pad_constant(conv2d_18_pad_before_t_in_0_ptr_const_ptr, conv2d_18_pad_before_t_out_0_ptr_ptr, (ai_handle)(conv2d_18_pad_before_v_pad_constant_value_const_s8), conv2d_18_pad_before_t_in_0_fmt_bitsize_const_s16, conv2d_18_pad_before_t_in_0_shape_h_const_u32, (ai_i32)(1), (ai_i32)(864), (ai_i32)(1152), (ai_i32)(1152), (ai_i32)(144), (ai_i32)(144));
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(18, 1, {(stai_ptr) conv2d_18_pad_before_t_out_0_ptr_ptr});
  }
  /* LITE_KERNEL_SECTION END conv2d_18_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_18 */
  {
      const ai_i8* conv2d_18_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 6912);
    const ai_i8* conv2d_18_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[32] + 0);
    const ai_i32* conv2d_18_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[33] + 0);
    ai_i8* conv2d_18_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 0);
    ai_i16* conv2d_18_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27456);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(18, 1, {(stai_ptr) conv2d_18_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_sssa8_ch(conv2d_18_t_in_0_ptr_const_s8, conv2d_18_t_in_0_shape_w_const_u16, conv2d_18_t_in_0_shape_h_const_u16, conv2d_18_t_in_0_shape_ch_const_u16, conv2d_18_t_weight_0_ptr_const_s8, conv2d_18_l_stride_1_const_u16, conv2d_18_l_stride_0_const_u16, conv2d_18_t_weight_1_ptr_const_s32, conv2d_18_t_in_0_fmt_zero_const_s8, conv2d_18_t_out_0_fmt_zero_const_s8, conv2d_18_t_in_0_fmt_scale_const_f32, conv2d_18_t_out_0_fmt_scale_const_f32, conv2d_18_t_weight_0_fmt_scale_const_f32, conv2d_18_t_out_0_ptr_s8, conv2d_18_t_out_0_shape_w_const_u16, conv2d_18_t_out_0_shape_h_const_u16, 0, 5329, conv2d_18_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(18, 1, {(stai_ptr) conv2d_18_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_18 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_19 */
  {
      const ai_i8* conv2d_19_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 0);
    const ai_i8* conv2d_19_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[34] + 0);
    const ai_i32* conv2d_19_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[35] + 0);
    ai_i8* conv2d_19_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 5184);
    ai_i16* conv2d_19_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27456);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(19, 1, {(stai_ptr) conv2d_19_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_19_t_in_0_ptr_const_s8, conv2d_19_t_in_0_shape_w_const_u16, conv2d_19_t_in_0_shape_h_const_u16, conv2d_19_l_stride_1_const_u16, conv2d_19_l_stride_0_const_u16, conv2d_19_t_in_0_shape_ch_const_u16, conv2d_19_t_weight_0_ptr_const_s8, conv2d_19_t_out_0_shape_ch_const_u16, conv2d_19_t_weight_1_ptr_const_s32, conv2d_19_t_in_0_fmt_zero_const_s8, conv2d_19_t_out_0_fmt_zero_const_s8, conv2d_19_t_in_0_fmt_scale_const_f32, conv2d_19_t_out_0_fmt_scale_const_f32, conv2d_19_t_weight_0_fmt_scale_const_f32, conv2d_19_l_out_ch_format_const_layer_format_type, conv2d_19_t_out_0_ptr_s8, 1, 976, conv2d_19_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(19, 1, {(stai_ptr) conv2d_19_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_19 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_20 */
  {
      const ai_i8* conv2d_20_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 5184);
    const ai_i8* conv2d_20_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[36] + 0);
    const ai_i32* conv2d_20_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[37] + 0);
    ai_i8* conv2d_20_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 0);
    ai_i16* conv2d_20_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 27456);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(20, 1, {(stai_ptr) conv2d_20_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_20_t_in_0_ptr_const_s8, conv2d_20_t_in_0_shape_w_const_u16, conv2d_20_t_in_0_shape_h_const_u16, conv2d_20_l_stride_1_const_u16, conv2d_20_l_stride_0_const_u16, conv2d_20_t_in_0_shape_ch_const_u16, conv2d_20_t_weight_0_ptr_const_s8, conv2d_20_t_out_0_shape_ch_const_u16, conv2d_20_t_weight_1_ptr_const_s32, conv2d_20_t_in_0_fmt_zero_const_s8, conv2d_20_t_out_0_fmt_zero_const_s8, conv2d_20_t_in_0_fmt_scale_const_f32, conv2d_20_t_out_0_fmt_scale_const_f32, conv2d_20_t_weight_0_fmt_scale_const_f32, conv2d_20_l_out_ch_format_const_layer_format_type, conv2d_20_t_out_0_ptr_s8, 1, 1440, conv2d_20_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(20, 1, {(stai_ptr) conv2d_20_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_20 */
  /* LITE_KERNEL_SECTION BEGIN pool_21 */
  {
    
  forward_lite_ap_integer_INT8_pool_21(net_ctx);
  }
  /* LITE_KERNEL_SECTION END pool_21 */
  /* LITE_KERNEL_SECTION BEGIN gemm_22 */
  {
    
  forward_lite_dense_integer_SSSA_ch_gemm_22(net_ctx);
  }
  /* LITE_KERNEL_SECTION END gemm_22 */
  /* LITE_KERNEL_SECTION BEGIN gemm_23 */
  {
    
  forward_lite_dense_integer_SSSA_ch_gemm_23(net_ctx);
  }
  /* LITE_KERNEL_SECTION END gemm_23 */
  /* LITE_KERNEL_SECTION BEGIN nl_24 */
  {
      ai_i8* nl_24_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_outputs[0] + 0);
    const ai_i8* nl_24_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 64);
    ai_i32* nl_24_t_scratch_0_ptr_s32 = (ai_i32*)(net_ctx->_activations[0] + 27456);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(24, 1, {(stai_ptr) nl_24_t_in_0_ptr_const_s8});
    
  forward_lite_nl_softmax_is8os8(nl_24_t_out_0_ptr_s8, nl_24_t_in_0_ptr_const_s8, nl_24_t_in_0_shape_ch_prod_const_u32, 1, 5, 2137700864, 22, -496, nl_24_t_scratch_0_ptr_s32);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(24, 1, {(stai_ptr) nl_24_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END nl_24 */
  return net_ctx->_return_code;
}

/*****************************************************************************/
/*  Getters APIs Section  */
STAI_API_ENTRY
stai_size stai_network_get_context_size()
{
  return (stai_size)STAI_NETWORK_CONTEXT_SIZE;
}

#if defined(HAVE_NETWORK_INFO)
STAI_API_ENTRY
stai_return_code stai_network_get_info(
  stai_network* network,
  stai_network_info* info)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, info==NULL, STAI_ERROR_NETWORK_INVALID_INFO, net_ctx->_return_code)

  // Copy of network info struct
  *info = g_network_info;

  return STAI_SUCCESS;
}
#endif


STAI_API_ENTRY
stai_return_code stai_network_get_activations(
  stai_network* network, stai_ptr* activations, stai_size* n_activations)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  _STAI_SET_ERROR(net_ctx, !n_activations, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_activations = STAI_NETWORK_ACTIVATIONS_NUM;
for (stai_size idx=0; activations && (idx<STAI_NETWORK_ACTIVATIONS_NUM); idx++) {
    // get address of the activations buffers
    activations[idx] = net_ctx->_activations[idx];
  }return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_weights(
  stai_network* network, stai_ptr* weights, stai_size* n_weights)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_weights, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_weights = STAI_NETWORK_WEIGHTS_NUM;
for (stai_size idx=0; weights && (idx<STAI_NETWORK_WEIGHTS_NUM); idx++) {
    // get address of the weights buffers
    weights[idx] = net_ctx->_weights[idx];
  }return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_inputs(
  stai_network* network, stai_ptr* inputs, stai_size* n_inputs)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_inputs, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_inputs = STAI_NETWORK_IN_NUM;
  for (stai_size idx=0; inputs && (idx<STAI_NETWORK_IN_NUM); idx++) {
    inputs[idx] = net_ctx->_inputs[idx];
  }
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_outputs(
  stai_network* network, stai_ptr* outputs, stai_size* n_outputs)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_outputs, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_outputs = STAI_NETWORK_OUT_NUM;
  for (stai_size idx=0; outputs && (idx<STAI_NETWORK_OUT_NUM); idx++) {
    outputs[idx] = net_ctx->_outputs[idx];
  }
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_error(
  stai_network* network)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  /* return 1st generated error or STAI_SUCCESS if no errors so far */
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_states(
  stai_network* network, stai_ptr* states, stai_size* n_states)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_states, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  /* get the number of internals states (supporting multi-heap also for internal states) */
  *n_states = STAI_NETWORK_STATES_NUM;

  STAI_UNUSED(states)
return net_ctx->_return_code;
}


/*****************************************************************************/
/*  Setters APIs Section  */

STAI_API_ENTRY
stai_return_code stai_network_set_activations(
  stai_network* network,
  const stai_ptr* activations,
  const stai_size n_activations)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
const uintptr_t _activations_alignment[] = STAI_NETWORK_ACTIVATIONS_ALIGNMENTS;
  STAI_PRINT("  [stai_network_set_activations] network(%p) activations[%d]: %p\n\n", net_ctx, n_activations, activations)
  _STAI_SET_ERROR(net_ctx, !activations,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_activations!=STAI_NETWORK_ACTIVATIONS_NUM,
                  STAI_ERROR_NETWORK_INVALID_ACTIVATIONS_NUM, net_ctx->_return_code)

  for (stai_size idx=0; activations && idx<STAI_NETWORK_ACTIVATIONS_NUM; idx++) {
    STAI_PRINT("  activation[%d]: %p\n", idx, activations[idx])
    _STAI_SET_ERROR(net_ctx, activations[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_ACTIVATIONS_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)activations[idx]) & (_activations_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_activations[idx] = activations[idx];
  }
  net_ctx->_inputs[0] = activations[0] + 9296;

  net_ctx->_outputs[0] = activations[0] + 0;
_stai_network_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_set_weights(
  stai_network* network,
  const stai_ptr* weights,
  const stai_size n_weights)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
const uintptr_t _weights_alignment[] = STAI_NETWORK_WEIGHTS_ALIGNMENTS;
  _STAI_SET_ERROR(net_ctx, !weights,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_weights!=STAI_NETWORK_WEIGHTS_NUM,
                  STAI_ERROR_NETWORK_INVALID_WEIGHTS_NUM, net_ctx->_return_code)
  for (stai_size idx=0; weights && idx<STAI_NETWORK_WEIGHTS_NUM; idx++) {
    STAI_PRINT("  weight[%d]: %p\n", idx, weights[idx])
    _STAI_SET_ERROR(net_ctx, weights[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_WEIGHTS_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)weights[idx]) & (_weights_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_weights[idx] = weights[idx];
  }_stai_network_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_set_inputs(
  stai_network* network,
  const stai_ptr* inputs,
  const stai_size n_inputs)
{
  const uintptr_t _inputs_alignment[] = STAI_NETWORK_IN_ALIGNMENTS;
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !inputs,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_inputs!=STAI_NETWORK_IN_NUM,
                  STAI_ERROR_NETWORK_INVALID_IN_NUM, net_ctx->_return_code)

  for (stai_size idx=0; inputs && idx<STAI_NETWORK_IN_NUM; idx++) {
    STAI_PRINT("  input[%d]: %p\n", idx, inputs[idx])
    _STAI_SET_ERROR(net_ctx, inputs[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_IN_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)inputs[idx]) & (_inputs_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_inputs[idx] = inputs[idx];
  }

  _stai_network_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_set_outputs(
  stai_network* network,
  const stai_ptr* outputs,
  const stai_size n_outputs)
{
  const uintptr_t _outputs_alignment[] = STAI_NETWORK_OUT_ALIGNMENTS;
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !outputs,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_outputs!=STAI_NETWORK_OUT_NUM,
                  STAI_ERROR_NETWORK_INVALID_OUT_NUM, net_ctx->_return_code)

  for (stai_size idx=0; outputs && idx<n_outputs; idx++) {
    STAI_PRINT("  output[%d]: %p\n", idx, outputs[idx])
    _STAI_SET_ERROR(net_ctx, outputs[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_OUT_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)outputs[idx]) & (_outputs_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_outputs[idx] = outputs[idx];
  }

  _stai_network_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_set_states(
  stai_network* network,
  const stai_ptr* states,
  const stai_size n_states)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  STAI_UNUSED(states)
  STAI_UNUSED(n_states)
_stai_network_check(net_ctx);
  return net_ctx->_return_code;
}

STAI_API_ENTRY
stai_return_code stai_network_set_callback(
  stai_network* network, const stai_event_cb cb, void* cb_cookie)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  STAI_PRINT("  set_callback %p cb %p cookie %p\n", net_ctx, cb, cb_cookie)
  // _STAI_SET_ERROR(net_ctx, cb==NULL, STAI_ERROR_NETWORK_INVALID_CALLBACK, net_ctx->_return_code)
  net_ctx->_callback = cb;
  net_ctx->_callback_cookie = cb_cookie;
  return net_ctx->_return_code;
}

#undef _STAI_SET_ERROR
#undef _STAI_CONTEXT_ALIGNMENT
#undef _STAI_CONTEXT_ACQUIRE
#undef _STAI_NETWORK_EVENT_NODE_START_CB
#undef _STAI_NETWORK_EVENT_NODE_STOP_CB
#undef _STAI_NETWORK_MODEL_SIGNATURE
#undef _STAI_NETWORK_DATETIME
#undef _STAI_NETWORK_COMPILE_DATETIME

