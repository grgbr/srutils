#ifndef _SREPO_COMMON_H
#define _SREPO_COMMON_H

#include <srutils/srepo/priv/common.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdio.h>

/**
 * Return codes used to traverse Yang trees.
 */
enum srepo_walk_ret {
	SREPO_SKIP_WALK_RET = -1,
	SREPO_CONT_WALK_RET = SR_ERR_OK
};

/**
 * Yang tree traversal events.
 */
enum srepo_walk_event {
	/** About to enter a node while travelling down a Yang tree. */
	SREPO_PRE_WALK_EVT,
	/** About to leave a node while travelling back up a Yang tree. */
	SREPO_POST_WALK_EVT,
	/** End of Yang tree traversal events marker. */
	SREPO_WALK_EVT_NR
};

static inline __srepo_nonull(1, 2) __printf(2, 0) __warn_result
int
srepo_vasprintf(char ** __restrict      string,
                const char * __restrict format,
                va_list                 args)
{
	srepo_assert(string);
	srepo_assert(format);

	int ret;

	ret = vasprintf(string, format, args);
	if (ret < 0) {
		if (errno == ENOMEM)
			srepo_abort();
	}

	return ret;
}

static inline __srepo_nonull(1, 2) __printf(2, 3) __warn_result
int
srepo_asprintf(char ** string, const char * format, ...)
{
	srepo_assert(string);
	srepo_assert(format);

	va_list args;
	int     ret;

	va_start(args, format);
	ret = srepo_vasprintf(string, format, args);
	va_end(args);

	return ret;
}

extern sr_error_t
srepo_acquire_context(sr_session_ctx_t *     session,
                      const struct ly_ctx ** context)
	__srepo_nonull(1, 2) __srepo_export;

static inline __srepo_nonull(1)
void
srepo_release_context(sr_session_ctx_t * session)
{
	srepo_assert(session);

	sr_session_release_context(session);
}

extern const char *
srepo_dstore_str(sr_datastore_t ds)
	__srepo_export;

static inline __srepo_nonull(1)
void
srepo_switch_dstore(sr_session_ctx_t * session, sr_datastore_t dstore)
{
	srepo_assert(session);

	sr_error_t ret __unused;

	ret = sr_session_switch_ds(session, dstore);
	srepo_assert(ret == SR_ERR_OK);
}

static inline __srepo_nonull(1) __warn_result
bool
srepo_has_changes(const sr_session_ctx_t * session)
{
	srepo_assert(session);
STROLL_IGNORE_WARN("-Wcast-qual")
	srepo_assert((sr_session_get_ds((sr_session_ctx_t *)session) ==
	                                SR_DS_STARTUP) ||
	             (sr_session_get_ds((sr_session_ctx_t *)session) ==
	                                SR_DS_RUNNING) ||
	             (sr_session_get_ds((sr_session_ctx_t *)session) ==
	                                SR_DS_CANDIDATE) ||
	             (sr_session_get_ds((sr_session_ctx_t *)session) ==
	                                SR_DS_OPERATIONAL));

	return !!sr_has_changes((sr_session_ctx_t *)session);
STROLL_RESTORE_WARN
}


extern sr_error_t
srepo_apply_changes(sr_session_ctx_t * session)
	__srepo_nonull(1) __warn_result __srepo_export;

extern sr_error_t
srepo_discard_changes(sr_session_ctx_t * session)
	__srepo_nonull(1) __srepo_export;

extern sr_error_t
srepo_discard_oper_changes(sr_session_ctx_t * session, const char * module)
	__srepo_nonull(1) __srepo_export;

extern sr_error_t
srepo_validate(sr_session_ctx_t * session, const char * module)
	__srepo_nonull(1) __warn_result __srepo_export;

extern sr_error_t
srepo_diff_config(sr_session_ctx_t * session,
                  sr_datastore_t     datastore,
                  struct lyd_node ** diff_tree)
	__srepo_nonull(1, 3) __warn_result __srepo_export;

extern sr_error_t
srepo_config_has_diff(sr_session_ctx_t * session, sr_datastore_t datastore)
	__srepo_nonull(1) __warn_result __srepo_export;

extern sr_error_t
srepo_copy_config(sr_session_ctx_t * session,
                  const char *       module,
                  sr_datastore_t     datastore)
	__srepo_nonull(1) __srepo_export;

/*
 * Replace an entire sysrepo configuration datastore with the data tree given in
 * argument.
 *
 * Datastore currently attached to @p session session MUST be either
 * `SR_DS_STARTUP`, `SR_DS_RUNNING` or `SR_DS_CANDIDATE`.
 *
 * In addition, the @p tree given in argument MUST have been created using the
 * YANG context related to the session given in argument.
 *
 * Note that `tree' data tree will be freed once this function call has
 * returned.
 */
extern sr_error_t
srepo_replace_config(sr_session_ctx_t * session,
                     const char *       module,
                     struct lyd_node *  tree)
	__srepo_nonull(1, 2, 3) __warn_result __srepo_export;

static inline __srepo_nonull(1) __warn_result
sr_datastore_t
srepo_session_dstore(const sr_session_ctx_t * session)
{
	srepo_assert(session);

STROLL_IGNORE_WARN("-Wcast-qual")
	return sr_session_get_ds((sr_session_ctx_t *)session);
STROLL_RESTORE_WARN
}

extern sr_error_t
srepo_session_start(sr_conn_ctx_t *     connection,
                    sr_datastore_t      datastore,
                    sr_session_ctx_t ** session)
	__srepo_nonull(1, 3) __warn_result __srepo_export;

extern sr_error_t
srepo_session_stop(sr_session_ctx_t * session)
	__srepo_nonull(1) __srepo_export;

extern sr_error_t
srepo_connect(sr_conn_ctx_t ** connection)
	__srepo_nonull(1) __warn_result __srepo_export;

extern sr_error_t
srepo_disconnect(sr_conn_ctx_t * connection)
	__srepo_nonull(1) __srepo_export;

#if defined(CONFIG_SREPO_PRINT)

extern sr_error_t
srepo_open_stdio_print(struct ly_out ** printer, FILE * stdio)
	__srepo_nonull(1, 2) __warn_result __srepo_export;

extern sr_error_t
srepo_open_fd_print(struct ly_out ** printer, int fd)
	__srepo_nonull(1) __warn_result __srepo_export;

static inline __srepo_nonull(1)
void
srepo_close_print(struct ly_out * printer)
{
	srepo_assert(printer);

	ly_out_free(printer, NULL, 0);
}

#endif /* defined(CONFIG_SREPO_PRINT) */

#endif /* _SREPO_COMMON_H */
