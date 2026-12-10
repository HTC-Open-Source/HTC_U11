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

#ifndef __TEE_CLIENT_TYPES_H__
#define __TEE_CLIENT_TYPES_H__

struct teec_uuid {
	u32 time_low;
	u16 time_mid;
	u16 time_hi_and_version;
	u8  clock_seq_and_node[8];
};

struct tee_identity {
	u32 login;
	struct teec_uuid uuid;
};

#endif 
