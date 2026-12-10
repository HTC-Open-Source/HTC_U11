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

#ifndef _MC_NQ_H_
#define _MC_NQ_H_

#include <linux/list.h>
#include <linux/mutex.h>

struct nq_session {
	
	u32			id;
	
	u32			payload;
	
	struct list_head	list;
	
	struct mutex		mutex;
	
	enum nq_notif_state {
		NQ_NOTIF_IDLE,		
		NQ_NOTIF_QUEUED,	
		NQ_NOTIF_SENT,		
		NQ_NOTIF_RECEIVED,	
		NQ_NOTIF_CONSUMED,	
		NQ_NOTIF_DEAD,		
	}			state;
	
	u64			cpu_clk;
	
	bool			is_gp;
};

int nq_init(void);
void nq_exit(void);

int nq_start(void);
void nq_stop(void);

int nq_suspend(void);
int nq_resume(void);
bool nq_suspended(void);

bool nq_get_idle_timeout(s32 *timeout);
void nq_reset_idle_timeout(void);

enum nq_scheduler_commands {
	MC_NQ_YIELD,
	MC_NQ_NSIQ,
};

void nq_register_scheduler(int (*scheduler_cb)(enum nq_scheduler_commands));
void nq_register_crash_handler(void (*crashhandler_cb)(void));
void nq_dump_status(void);
void nq_update_time(void);
union mcp_message *nq_get_mcp_message(void);
struct interworld_session *nq_get_iwp_buffer(void);
void nq_register_notif_handler(void (*handler)(u32 id, u32 payload), bool iwp);

void nq_session_init(struct nq_session *session, bool is_gp);
bool nq_session_is_gp(const struct nq_session *session);
u64 nq_session_notif_cpu_clk(const struct nq_session *session);
void nq_session_exit(struct nq_session *session);
void nq_session_state_update(struct nq_session *session,
			     enum nq_notif_state state);
const char *nq_session_state_string(struct nq_session *session);
int nq_session_notify(struct nq_session *session, u32 id, u32 payload);
bool nq_notifications_flush(void);

#endif 
