/*
 * Copyright (c) 2016 TRUSTONIC LIMITED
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

#ifndef MCIIWP_H_
#define MCIIWP_H_

#include "public/GP/tee_client_types.h" 

#define MAX_IW_SESSION 256

#define SID_OPEN_SESSION        (0x00010000)
#define SID_INVOKE_COMMAND      (0x00020000)
#define SID_CLOSE_SESSION       (0x00030000)
#define SID_CANCEL_OPERATION    (0x00040000)
#define SID_MEMORY_REFERENCE    (0x00050000)
#define SID_OPEN_TA             (0x00060000)
#define SID_REQ_TA              (0x00070000)

#define SID_IWP_NOTIFICATION \
	(SID_OPEN_SESSION | SID_INVOKE_COMMAND | SID_CLOSE_SESSION | \
	 SID_CANCEL_OPERATION | SID_MEMORY_REFERENCE | SID_OPEN_TA | SID_REQ_TA)

struct interworld_parameter_value {
	u32	a;
	u32	b;
	u8	unused[8];
};

struct interworld_parameter_memref {
	u32	offset;
	u32	size;
	u32	memref_handle;
	u32	unused;
};

struct interworld_parameter_tmpref {
	u16	wsm_type;
	u16	offset;
	u32	size;
	u64	physical_address;
};

union interworld_parameter {
	struct interworld_parameter_value	value;
	struct interworld_parameter_memref	memref;
	struct interworld_parameter_tmpref	tmpref;
};

struct interworld_session {
	u32	status;
	u32	return_origin;
	u16	session_handle;
	u16	param_types;

	union {
		u32 command_id;    
		u32 login;         
	};

	union interworld_parameter params[4];

	
	struct teec_uuid target_uuid;
	struct teec_uuid client_uuid;
};

#endif 
