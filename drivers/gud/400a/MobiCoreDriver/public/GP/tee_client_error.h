/*
 * Copyright (c) 2013-2016 TRUSTONIC LIMITED
 * All Rights Reserved.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef __TEE_CLIENT_ERROR_H__
#define __TEE_CLIENT_ERROR_H__

#define TEEC_SUCCESS                      ((uint32_t)0x00000000)

#define TEEC_ERROR_GENERIC                ((uint32_t)0xFFFF0000)

#define TEEC_ERROR_ACCESS_DENIED          ((uint32_t)0xFFFF0001)

#define TEEC_ERROR_CANCEL                 ((uint32_t)0xFFFF0002)

#define TEEC_ERROR_ACCESS_CONFLICT        ((uint32_t)0xFFFF0003)

#define TEEC_ERROR_EXCESS_DATA            ((uint32_t)0xFFFF0004)

#define TEEC_ERROR_BAD_FORMAT             ((uint32_t)0xFFFF0005)

#define TEEC_ERROR_BAD_PARAMETERS         ((uint32_t)0xFFFF0006)

#define TEEC_ERROR_BAD_STATE              ((uint32_t)0xFFFF0007)

#define TEEC_ERROR_ITEM_NOT_FOUND         ((uint32_t)0xFFFF0008)

#define TEEC_ERROR_NOT_IMPLEMENTED        ((uint32_t)0xFFFF0009)

#define TEEC_ERROR_NOT_SUPPORTED          ((uint32_t)0xFFFF000A)

#define TEEC_ERROR_NO_DATA                ((uint32_t)0xFFFF000B)

#define TEEC_ERROR_OUT_OF_MEMORY          ((uint32_t)0xFFFF000C)

#define TEEC_ERROR_BUSY                   ((uint32_t)0xFFFF000D)

#define TEEC_ERROR_COMMUNICATION          ((uint32_t)0xFFFF000E)

#define TEEC_ERROR_SECURITY               ((uint32_t)0xFFFF000F)

#define TEEC_ERROR_SHORT_BUFFER           ((uint32_t)0xFFFF0010)

#define TEEC_ERROR_TARGET_DEAD            ((uint32_t)0xFFFF3024)

#define TEEC_ERROR_STORAGE_NO_SPACE       ((uint32_t)0xFFFF3041)

#endif 

