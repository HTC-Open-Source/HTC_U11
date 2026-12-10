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

#ifndef _MC_IWP_H_
#define _MC_IWP_H_

#include "mci/mcloadformat.h"		

#include "mcp.h" 

struct iwp_session {
	
	struct nq_session	nq_session;
	
	u32			sid;
	
	u32			slot;
	
	struct list_head	list;
	
	struct mutex		notif_wait_lock;	
	
	struct completion	completion;
	
	struct mutex		exit_code_lock;
	
	s32			exit_code;
	
	struct mutex		iws_lock;
	
	enum iwp_session_state {
		IWP_SESSION_RUNNING,
		IWP_SESSION_CLOSE_FAILED,
		IWP_SESSION_CLOSE_REQUESTED,
		IWP_SESSION_CLOSE_NOTIFIED,
		IWP_SESSION_CLOSING,
		IWP_SESSION_CLOSED,
		IWP_SESSION_DYING,
		IWP_SESSION_PROXY_CLOSING,
		IWP_SESSION_DESTROYED,
	}			state;
	
	struct identity		client_identity;
};

struct iwp_buffer_map {
	struct mcp_buffer_map map;
	u32 sva;
};

void iwp_session_init(struct iwp_session *session,
		      const struct identity *identity);

static inline u32 iwp_session_id(struct iwp_session *session)
{
	return session->sid;
}

static inline u32 iwp_session_slot(struct iwp_session *session)
{
	return session->slot;
}

int iwp_set_ret(int ret, struct gp_return *gp_ret);

int iwp_register_shared_mem(
	struct mcp_buffer_map *map,
	struct gp_return *gp_ret);
int iwp_release_shared_mem(
	struct mcp_buffer_map *map);
int iwp_open_session_prepare(
	struct iwp_session *session,
	const struct tee_object *obj,
	struct gp_operation *operation,
	struct mc_ioctl_buffer *bufs,
	struct gp_shared_memory **parents,
	struct gp_return *gp_ret);
void iwp_open_session_abort(
	struct iwp_session *iwp_session);
int iwp_open_session(
	struct iwp_session *iwp_session,
	struct gp_operation *operation,
	struct mcp_buffer_map *ta_map,
	const struct iwp_buffer_map *maps,
	struct gp_return *gp_ret);
int iwp_close_session(
	struct iwp_session *iwp_session);
int iwp_invoke_command_prepare(
	struct iwp_session *iwp_session,
	u32 command_id,
	struct gp_operation *operation,
	struct mc_ioctl_buffer *bufs,
	struct gp_shared_memory **parents,
	struct gp_return *gp_ret);
void iwp_invoke_command_abort(
	struct iwp_session *iwp_session);
int iwp_invoke_command(
	struct iwp_session *iwp_session,
	struct gp_operation *operation,
	const struct iwp_buffer_map *maps,
	struct gp_return *gp_ret);
int iwp_request_cancellation(
	u32 slot);

int iwp_init(void);
void iwp_exit(void);
int iwp_start(void);
void iwp_stop(void);

#endif 
