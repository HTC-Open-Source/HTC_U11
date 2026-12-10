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

#ifndef _MC_USER_H_
#define _MC_USER_H_

#define MCDRVMODULEAPI_VERSION_MAJOR 6
#define MCDRVMODULEAPI_VERSION_MINOR 3

#include <linux/types.h>

#ifndef __KERNEL__
#define BIT(n)				(1 << n)
#endif 

#define MC_USER_DEVNODE			"mobicore-user"

#define MC_PRODUCT_ID_LEN		64

#define MC_IO_SESSION_REMOTE_BUFFERS	BIT(0)
#define MC_IO_SESSION_NO_MULTIMAP	BIT(1)

#define MC_MAP_MAX			4

#define BUFFER_LENGTH_MAX		0x100000

#define MC_IO_MAP_INPUT			BIT(0)
#define MC_IO_MAP_OUTPUT		BIT(1)
#define MC_IO_MAP_INPUT_OUTPUT		(MC_IO_MAP_INPUT | MC_IO_MAP_OUTPUT)
#define MC_IO_MAP_PERSISTENT		BIT(20)

struct mc_uuid_t {
	__u8		value[16];	
};

enum mc_login_type {
	LOGIN_PUBLIC = 0,
	LOGIN_USER,
	LOGIN_GROUP,
	LOGIN_APPLICATION = 4,
	LOGIN_USER_APPLICATION,
	LOGIN_GROUP_APPLICATION,
};

struct mc_identity {
	enum mc_login_type	login_type;
	union {
		__u8		login_data[16];
		gid_t		gid;		
		struct {
			uid_t	euid;
			uid_t	ruid;
		} uid;
	};
};

struct mc_ioctl_open_session {
	struct mc_uuid_t uuid;		
	__u32		is_gp_uuid;	
	__u32		sid;            
	__u64		tci;		
	__u32		tcilen;		
	struct mc_identity identity;	
	__s32		client_fd;	
};

struct mc_ioctl_open_trustlet {
	__u32		sid;		
	__u32		spid;		
	__u64		buffer;		
	__u32		tlen;		
	__u64		tci;		
	__u32		tcilen;		
	__s32		client_fd;	
};

struct mc_ioctl_wait {
	__u32		sid;		
	__s32		timeout;	
	__u32		partial;	
};

struct mc_ioctl_alloc {
	__u32		len;		
	__u32		handle;		
};

struct mc_ioctl_buffer {
	__u64		va;		
	__u32		len;		
	__u64		sva;		
	__u32		flags;		
};

struct mc_ioctl_map {
	__u32		sid;		
	__s32		client_fd;	
	struct mc_ioctl_buffer buf;	
};

struct mc_ioctl_geterr {
	__u32		sid;		
	__s32		value;		
};

struct mc_version_info {
	char product_id[MC_PRODUCT_ID_LEN]; 
	__u32	version_mci;		
	__u32	version_so;		
	__u32	version_mclf;		
	__u32	version_container;	
	__u32	version_mc_config;	
	__u32	version_tl_api;		
	__u32	version_dr_api;		
	__u32	version_nwd;		
};

struct gp_value {
	__u32			a;
	__u32			b;
};

struct gp_temp_memref {
	__u64			buffer;
	__u64			size;
};

struct gp_shared_memory {
	__u64			buffer;
	__u64			size;
	__u32			flags;
};

struct gp_regd_memref {
	struct gp_shared_memory	parent;
	__u64			size;
	__u64			offset;
};

union gp_param {
	struct gp_temp_memref	tmpref;
	struct gp_regd_memref	memref;
	struct gp_value		value;
};

struct gp_operation {
	__u32			started;
	__u32			param_types;
	union gp_param		params[4];
};

struct gp_return {
	__u32			origin;
	__u32			value;
};

struct mc_ioctl_gp_initialize_context {
	struct gp_return	ret;		
};

struct mc_ioctl_gp_register_shared_mem {
	struct gp_shared_memory	memref;
	struct gp_return	ret;		
	__s32			client_fd;	
};

struct mc_ioctl_gp_release_shared_mem {
	struct gp_shared_memory	memref;
};

struct mc_ioctl_gp_open_session {
	struct mc_uuid_t	uuid;		
	struct mc_identity	identity;	
	struct gp_operation	operation;	
	struct gp_return	ret;		
	__u32			session_id;	
	__s32			client_fd;	
};

struct mc_ioctl_gp_close_session {
	__u32			session_id;	
};

struct mc_ioctl_gp_invoke_command {
	struct gp_operation	operation;	
	__u32			session_id;	
	__u32			command_id;	
	struct gp_return	ret;		
	__s32			client_fd;	
};

struct mc_ioctl_gp_request_cancellation {
	struct gp_operation	operation;	
};

#define MC_IOC_MAGIC	'M'

#define MC_IO_OPEN_SESSION \
	_IOWR(MC_IOC_MAGIC, 0, struct mc_ioctl_open_session)
#define MC_IO_OPEN_TRUSTLET \
	_IOWR(MC_IOC_MAGIC, 1, struct mc_ioctl_open_trustlet)
#define MC_IO_CLOSE_SESSION \
	_IO(MC_IOC_MAGIC, 2)
#define MC_IO_NOTIFY \
	_IO(MC_IOC_MAGIC, 3)
#define MC_IO_WAIT \
	_IOW(MC_IOC_MAGIC, 4, struct mc_ioctl_wait)
#define MC_IO_MAP \
	_IOWR(MC_IOC_MAGIC, 5, struct mc_ioctl_map)
#define MC_IO_UNMAP \
	_IOW(MC_IOC_MAGIC, 6, struct mc_ioctl_map)
#define MC_IO_ERR \
	_IOWR(MC_IOC_MAGIC, 7, struct mc_ioctl_geterr)
#define MC_IO_HAS_SESSIONS \
	_IO(MC_IOC_MAGIC, 8)
#define MC_IO_VERSION \
	_IOR(MC_IOC_MAGIC, 9, struct mc_version_info)
#define MC_IO_GP_INITIALIZE_CONTEXT \
	_IOW(MC_IOC_MAGIC, 20, struct mc_ioctl_gp_initialize_context)
#define MC_IO_GP_REGISTER_SHARED_MEM \
	_IOWR(MC_IOC_MAGIC, 21, struct mc_ioctl_gp_register_shared_mem)
#define MC_IO_GP_RELEASE_SHARED_MEM \
	_IOW(MC_IOC_MAGIC, 23, struct mc_ioctl_gp_release_shared_mem)
#define MC_IO_GP_OPEN_SESSION \
	_IOWR(MC_IOC_MAGIC, 24, struct mc_ioctl_gp_open_session)
#define MC_IO_GP_CLOSE_SESSION \
	_IOW(MC_IOC_MAGIC, 25, struct mc_ioctl_gp_close_session)
#define MC_IO_GP_INVOKE_COMMAND \
	_IOWR(MC_IOC_MAGIC, 26, struct mc_ioctl_gp_invoke_command)
#define MC_IO_GP_REQUEST_CANCELLATION \
	_IOW(MC_IOC_MAGIC, 27, struct mc_ioctl_gp_request_cancellation)

#endif 
