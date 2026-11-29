/**
 ****************************************************************************************
 *
 * @file user_custs1_def.c
 *
 * @brief Custom Server 1 (CUSTS1) profile database definitions.
 *
 * Copyright (C) 2016-2025 Renesas Electronics Corporation and/or its affiliates.
 * All rights reserved. Confidential Information.
 *
 * This software ("Software") is supplied by Renesas Electronics Corporation and/or its
 * affiliates ("Renesas"). Renesas grants you a personal, non-exclusive, non-transferable,
 * revocable, non-sub-licensable right and license to use the Software, solely if used in
 * or together with Renesas products. You may make copies of this Software, provided this
 * copyright notice and disclaimer ("Notice") is included in all such copies. Renesas
 * reserves the right to change or discontinue the Software at any time without notice.
 *
 * THE SOFTWARE IS PROVIDED "AS IS". RENESAS DISCLAIMS ALL WARRANTIES OF ANY KIND,
 * WHETHER EXPRESS, IMPLIED, OR STATUTORY, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT. TO THE
 * MAXIMUM EXTENT PERMITTED UNDER LAW, IN NO EVENT SHALL RENESAS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, SPECIAL, INCIDENTAL OR CONSEQUENTIAL DAMAGES ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE, EVEN IF RENESAS HAS BEEN ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGES. USE OF THIS SOFTWARE MAY BE SUBJECT TO TERMS AND CONDITIONS CONTAINED IN
 * AN ADDITIONAL AGREEMENT BETWEEN YOU AND RENESAS. IN CASE OF CONFLICT BETWEEN THE TERMS
 * OF THIS NOTICE AND ANY SUCH ADDITIONAL LICENSE AGREEMENT, THE TERMS OF THE AGREEMENT
 * SHALL TAKE PRECEDENCE. BY CONTINUING TO USE THIS SOFTWARE, YOU AGREE TO THE TERMS OF
 * THIS NOTICE.IF YOU DO NOT AGREE TO THESE TERMS, YOU ARE NOT PERMITTED TO USE THIS
 * SOFTWARE.
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @defgroup USER_CONFIG
 * @ingroup USER
 * @brief Custom server 1 (CUSTS1) profile database definitions.
 *
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include <stdint.h>
#include "co_utils.h"
#include "prf_types.h"
#include "attm_db_128.h"
#include "user_custs1_def.h"

/*
 * LOCAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

// Service 1 of the custom server 1
static const att_svc_desc128_t custs1_svc1                      						= DEF_SVC1_UUID_128;

static const uint8_t SVC1_CTRL_POINT_1_UUID_128[ATT_UUID_128_LEN]      		  = DEF_SVC1_CTRL_POINT_1_UUID_128;
static const uint8_t SVC1_ACC_DATA_UUID_128[ATT_UUID_128_LEN]               = DEF_SVC1_ACC_DATA_UUID_128;

// Service 2 of the custom server 1
static const att_svc_desc128_t custs1_svc2                      						= DEF_SVC2_UUID_128;

static const uint8_t SVC2_CTRL_POINT_2_UUID_128[ATT_UUID_128_LEN]      		  = DEF_SVC2_CTRL_POINT_2_UUID_128;
static const uint8_t SVC2_TEMP_VAL_UUID_128[ATT_UUID_128_LEN]      			    = DEF_SVC2_TEMPERATURE_VAL_UUID_128;

// Service 3 of the custom server 1
static const att_svc_desc128_t custs1_svc3                      						= DEF_SVC3_UUID_128;

static const uint8_t SVC3_DIAGNOSTIC_DATA_UUID_128[ATT_UUID_128_LEN]        = DEF_SVC3_DIAGNOSTIC_DATA_UUID_128;

// Attribute specifications
static const uint16_t att_decl_svc       			= ATT_DECL_PRIMARY_SERVICE;
static const uint16_t att_decl_char      			= ATT_DECL_CHARACTERISTIC;
static const uint16_t att_desc_cfg       			= ATT_DESC_CLIENT_CHAR_CFG;
static const uint16_t att_desc_user_desc 			= ATT_DESC_CHAR_USER_DESCRIPTION;
static const uint16_t att_desc_pres_format		= ATT_DESC_CHAR_PRES_FORMAT;
	
static const uint8_t SVC2_TEMP_PRES_FORMAT[] = {
    0x0E,          // Format:      sint16
    0xFF,          // Exponent:    -1  (value x 10^-1)
    0x2F, 0x27,    // Unit:        0x272F, degree Celsius
    0x01,          // Namespace:   Bluetooth SIG
    0x00, 0x00     // Description: 0x0000
};

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

const uint8_t custs1_services[]  = {SVC1_IDX_SVC, SVC2_IDX_SVC, SVC3_IDX_SVC, CUSTS1_IDX_NB};
const uint8_t custs1_services_size = ARRAY_LEN(custs1_services) - 1;
const uint16_t custs1_att_max_nb = CUSTS1_IDX_NB;

/// Full CUSTS1 Database Description - Used to add attributes into the database
const struct attm_desc_128 custs1_att_db[CUSTS1_IDX_NB] =
{
    /*************************
     * Service 1 configuration
     *************************
     */

    // Service 1 Declaration
    [SVC1_IDX_SVC]                     			 = {(uint8_t*)&att_decl_svc, ATT_UUID_128_LEN, PERM(RD, ENABLE),
																								sizeof(custs1_svc1), sizeof(custs1_svc1), (uint8_t*)&custs1_svc1},

    // Control Point 1 Characteristic Declaration
    [SVC1_IDX_CONTROL_POINT_1_CHAR]      		 = {(uint8_t*)&att_decl_char, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																								0, 0, NULL},

#if defined(RELEASE_BUILD)																								
    // Control Point 1 Characteristic Value
    [SVC1_IDX_CONTROL_POINT_1_VAL]       		 = {SVC1_CTRL_POINT_1_UUID_128, ATT_UUID_128_LEN, PERM(RD, UNAUTH) | PERM(WR, UNAUTH) | PERM(WRITE_REQ, ENABLE),
																								DEF_SVC1_CTRL_POINT_1_CHAR_LEN, 0, NULL},
#else
		// Control Point 1 Characteristic Value
    [SVC1_IDX_CONTROL_POINT_1_VAL]       		 = {SVC1_CTRL_POINT_1_UUID_128, ATT_UUID_128_LEN, PERM(RD, ENABLE) | PERM(WR, ENABLE) | PERM(WRITE_REQ, ENABLE),
																								DEF_SVC1_CTRL_POINT_1_CHAR_LEN, 0, NULL},																						
#endif
    // Control Point 1 Characteristic User Description
    [SVC1_IDX_CONTROL_POINT_1_USER_DESC] 		 = {(uint8_t*)&att_desc_user_desc, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																								sizeof(DEF_SVC1_CONTROL_POINT_1_USER_DESC) - 1, sizeof(DEF_SVC1_CONTROL_POINT_1_USER_DESC) - 1,
																								(uint8_t *) DEF_SVC1_CONTROL_POINT_1_USER_DESC},

    // Accelerometer Characteristic Declaration
    [SVC1_IDX_ACCELEROMETER_CHAR]          	 = {(uint8_t*)&att_decl_char, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																								0, 0, NULL},

#if defined(RELEASE_BUILD)																									
    // Accelerometer Characteristic Value
    [SVC1_IDX_ACCELEROMETER_VAL]           	 = {SVC1_ACC_DATA_UUID_128, ATT_UUID_128_LEN, PERM(NTF, ENABLE)|
																								PERM(RD, UNAUTH), DEF_SVC1_ACC_DATA_CHAR_LEN, 0, NULL},
#else
    // Accelerometer Characteristic Value
    [SVC1_IDX_ACCELEROMETER_VAL]           	 = {SVC1_ACC_DATA_UUID_128, ATT_UUID_128_LEN, PERM(NTF, ENABLE)|
																								PERM(RD, ENABLE), DEF_SVC1_ACC_DATA_CHAR_LEN, 0, NULL},
#endif																								
		// Accelerometer Characteristic Configuration Descriptor
    [SVC1_IDX_ACCELEROMETER_NTF_CFG]       	 = {(uint8_t*)&att_desc_cfg, ATT_UUID_16_LEN, PERM(RD, ENABLE) | PERM(WR, ENABLE) | PERM(WRITE_REQ, ENABLE),
                                               sizeof(uint16_t), 0, NULL},

    // Accelerometer Characteristic User Description
    [SVC1_IDX_ACCELEROMETER_USER_DESC]     	 = {(uint8_t*)&att_desc_user_desc, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																							 sizeof(DEF_SVC1_ACC_DATA_USER_DESC) - 1, sizeof(DEF_SVC1_ACC_DATA_USER_DESC) - 1,
																							 (uint8_t *) DEF_SVC1_ACC_DATA_USER_DESC},

    
    /*************************
     * Service 2 configuration
     *************************
     */

    // Service 2 Declaration
    [SVC2_IDX_SVC]                     			 = {(uint8_t*)&att_decl_svc, ATT_UUID_128_LEN, PERM(RD, ENABLE),
																								sizeof(custs1_svc2), sizeof(custs1_svc2), (uint8_t*)&custs1_svc2},

    // Control Point 2 Characteristic Declaration
    [SVC2_IDX_CONTROL_POINT_2_CHAR]      		 = {(uint8_t*)&att_decl_char, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																								0, 0, NULL},

#if defined(RELEASE_BUILD)																								
    // Control Point 2 Characteristic Value
    [SVC2_IDX_CONTROL_POINT_2_VAL]       		 = {SVC2_CTRL_POINT_2_UUID_128, ATT_UUID_128_LEN, PERM(RD, UNAUTH) | PERM(WR, UNAUTH) | PERM(WRITE_REQ, ENABLE),
																								DEF_SVC2_CTRL_POINT_2_CHAR_LEN, 0, NULL},
#else
		// Control Point 2 Characteristic Value
    [SVC2_IDX_CONTROL_POINT_2_VAL]       		 = {SVC2_CTRL_POINT_2_UUID_128, ATT_UUID_128_LEN, PERM(RD, ENABLE) | PERM(WR, ENABLE) | PERM(WRITE_REQ, ENABLE),
																								DEF_SVC2_CTRL_POINT_2_CHAR_LEN, 0, NULL},																						
#endif
																								
    // Control Point 2 Characteristic User Description
    [SVC2_IDX_CONTROL_POINT_2_USER_DESC] 		 = {(uint8_t*)&att_desc_user_desc, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																								sizeof(DEF_SVC2_CONTROL_POINT_2_USER_DESC) - 1, sizeof(DEF_SVC2_CONTROL_POINT_2_USER_DESC) - 1,
																								(uint8_t *) DEF_SVC2_CONTROL_POINT_2_USER_DESC},

    // Temperature Characteristic Declaration
    [SVC2_IDX_TEMPERATURE_CHAR]          		 = {(uint8_t*)&att_decl_char, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																								0, 0, NULL},

#if defined(RELEASE_BUILD)																								
    // Temperature Characteristic Value
    [SVC2_IDX_TEMPERATURE_VAL]           		 = {SVC2_TEMP_VAL_UUID_128, ATT_UUID_128_LEN, PERM(NTF, ENABLE)|
																								PERM(RD, UNAUTH), DEF_SVC2_TEMPERATURE_VAL_CHAR_LEN, 0, NULL},
#else
    // Temperature Characteristic Value
    [SVC2_IDX_TEMPERATURE_VAL]           		 = {SVC2_TEMP_VAL_UUID_128, ATT_UUID_128_LEN, PERM(NTF, ENABLE)|
																								PERM(RD, ENABLE), DEF_SVC2_TEMPERATURE_VAL_CHAR_LEN, 0, NULL},
#endif																								
		// Temperature Characteristic Configuration Descriptor
    [SVC2_IDX_TEMPERATURE_NTF_CFG]       		 = {(uint8_t*)&att_desc_cfg, ATT_UUID_16_LEN, PERM(RD, ENABLE) | PERM(WR, ENABLE) | PERM(WRITE_REQ, ENABLE),
                                                sizeof(uint16_t), 0, NULL},
		
		// Temperature Characteristic Presentation Format Descriptor
		[SVC2_IDX_TEMPERATURE_PRES_FORMAT_DESC]	 = {(uint8_t*)&att_desc_pres_format, ATT_UUID_16_LEN, PERM(RD, ENABLE), 
																								sizeof(SVC2_TEMP_PRES_FORMAT), sizeof(SVC2_TEMP_PRES_FORMAT), 
		                                            (uint8_t *)SVC2_TEMP_PRES_FORMAT},

    // Temperature Characteristic User Description
    [SVC2_IDX_TEMPERATURE_USER_DESC]     		 = {(uint8_t*)&att_desc_user_desc, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																								sizeof(DEF_SVC2_TEMPERATURE_VAL_USER_DESC) - 1, sizeof(DEF_SVC2_TEMPERATURE_VAL_USER_DESC) - 1,
																								(uint8_t *) DEF_SVC2_TEMPERATURE_VAL_USER_DESC},
																						
		/*************************
     * Service 3 configuration
     *************************
     */
																								
		// Service 3 Declaration
    [SVC3_IDX_SVC]                     			 = {(uint8_t*)&att_decl_svc, ATT_UUID_128_LEN, PERM(RD, ENABLE),
																								sizeof(custs1_svc3), sizeof(custs1_svc3), (uint8_t*)&custs1_svc3},
		
		// Diagnostic Characteristic Declaration
    [SVC3_IDX_DIAGNOSTIC_DATA_CHAR]           = {(uint8_t*)&att_decl_char, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																								0, 0, NULL},

    // Diagnostic Characteristic Value
    [SVC3_IDX_DIAGNOSTIC_DATA_VAL]            = {SVC3_DIAGNOSTIC_DATA_UUID_128, ATT_UUID_128_LEN, PERM(RD, ENABLE), 
																								PERM(RI, ENABLE) | DEF_SVC3_DIAGNOSTIC_DATA_CHAR_LEN, 0, NULL},

		// Diagnostic Characteristic User Description
    [SVC3_IDX_DIAGNOSTIC_DATA_USER_DESC]      = {(uint8_t*)&att_desc_user_desc, ATT_UUID_16_LEN, PERM(RD, ENABLE),
																								sizeof(DEF_SVC3_DIAGNOSTIC_DATA_USER_DESC) - 1, sizeof(DEF_SVC3_DIAGNOSTIC_DATA_USER_DESC) - 1,
																								(uint8_t *) DEF_SVC3_DIAGNOSTIC_DATA_USER_DESC},
};

/// @} USER_CONFIG
