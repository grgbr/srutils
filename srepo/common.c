#include "common.h"
#include <srutils/srepo/xpath.h>
#include <srutils/srepo/data.h>

sr_error_t
srepo_ly_error(LY_ERR error)
{
	switch (error) {
	case LY_SUCCESS:
		return SR_ERR_OK;
	case LY_EMEM:
		return SR_ERR_NO_MEMORY;
	case LY_ESYS:
		return SR_ERR_SYS;
	case LY_EINVAL:
		return SR_ERR_INVAL_ARG;
	case LY_EEXIST:
		return SR_ERR_EXISTS;
	case LY_ENOTFOUND:
		return SR_ERR_NOT_FOUND;
	case LY_EVALID:
		return SR_ERR_VALIDATION_FAILED;
	case LY_EDENIED:
		return SR_ERR_OPERATION_FAILED;
	case LY_EINT:
	case LY_EINCOMPLETE:
	case LY_ERECOMPILE:
	case LY_ENOT:
	case LY_EOTHER:
	case LY_EPLUGIN:
		return SR_ERR_LY;
	default:
		srepo_assert(0);
		return SR_ERR_LY;
	}
}

sr_error_t
srepo_sys_error(int error)
{
	switch (error) {
	case 0:
		return SR_ERR_OK;
	case -ENODEV:
	case -ENOENT:
		return SR_ERR_NOT_FOUND;
	case -EINVAL:
	case -ENODATA:
	case -ENAMETOOLONG:
		return SR_ERR_INVAL_ARG;
	case -ENOTSUP:
		return SR_ERR_UNSUPPORTED;
	case -EPERM:
		return SR_ERR_OPERATION_FAILED;
	case -EACCES:
		return SR_ERR_UNAUTHORIZED;
	case -ETIME:
	case -ETIMEDOUT:
		return SR_ERR_TIME_OUT;
	case -ENOLCK:
	case -EDEADLOCK:
		return SR_ERR_LOCKED;
	case -EAGAIN:
		return SR_ERR_CALLBACK_SHELVE;
	case -ENOMEM:
		return SR_ERR_NO_MEMORY;
	case -EIO:
	default:
		return SR_ERR_SYS;
	}
}

sr_error_t
srepo_acquire_context(sr_session_ctx_t *     session,
                      const struct ly_ctx ** context)
{
	srepo_assert(session);
	srepo_assert(context);

	const struct ly_ctx * ctx;

	ctx = sr_session_acquire_context(session);
	if (!ctx) {
		const sr_error_info_t * einfo;
		int                     err __unused;

		err = sr_session_get_error(session, &einfo);
		srepo_assert(!err);
		srepo_assert(einfo->err->err_code != SR_ERR_OK);
		if (einfo->err->err_code == SR_ERR_NO_MEMORY)
			srepo_abort();

		return einfo->err->err_code;
	}

	*context = ctx;

	return SR_ERR_OK;
}

const char *
srepo_dstore_str(sr_datastore_t ds)
{
	switch (ds) {
	case SR_DS_RUNNING:
		return "running";
	case SR_DS_STARTUP:
		return "startup";
	case SR_DS_CANDIDATE:
		return "candidate";
	case SR_DS_OPERATIONAL:
		return "operational";
	case SR_DS_FACTORY_DEFAULT:
		return "factory-default";
	default:
		srepo_assert(0);
		return "??";
	}
}

sr_error_t
srepo_apply_changes(sr_session_ctx_t * session)
{
	srepo_assert(session);

	sr_error_t err;

	err = sr_apply_changes(session, 0);
	if (err == SR_ERR_OK)
		return SR_ERR_OK;

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

sr_error_t
srepo_discard_changes(sr_session_ctx_t * session)
{
	srepo_assert(session);

	sr_error_t err;

	err = sr_discard_changes(session);
	if (err == SR_ERR_OK)
		return SR_ERR_OK;

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

sr_error_t
srepo_discard_oper_changes(sr_session_ctx_t * session, const char * module)
{
	srepo_assert(session);
	srepo_assert(!module || module[0]);

	sr_error_t err;

	err = sr_discard_oper_changes(session, module, 0);
	if (err == SR_ERR_OK)
		return SR_ERR_OK;

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

sr_error_t
srepo_validate(sr_session_ctx_t * session, const char * module)
{
	srepo_assert(session);
	srepo_assert((sr_session_get_ds(session) == SR_DS_STARTUP) ||
	             (sr_session_get_ds(session) == SR_DS_RUNNING) ||
	             (sr_session_get_ds(session) == SR_DS_CANDIDATE) ||
	             (sr_session_get_ds(session) == SR_DS_FACTORY_DEFAULT));

	sr_error_t err;

	err = sr_validate(session, module, 0);
	if (err == SR_ERR_OK)
		return SR_ERR_OK;

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

sr_error_t
srepo_diff_config(sr_session_ctx_t * session,
                  sr_datastore_t     datastore,
                  struct lyd_node ** diff_tree)
{
	srepo_assert(session);
	srepo_assert(!srepo_has_changes(session));
	srepo_assert((sr_session_get_ds(session) == SR_DS_STARTUP) ||
	             (sr_session_get_ds(session) == SR_DS_RUNNING) ||
	             (sr_session_get_ds(session) == SR_DS_CANDIDATE));
	srepo_assert((datastore == SR_DS_STARTUP) ||
	             (datastore == SR_DS_RUNNING) ||
	             (datastore == SR_DS_CANDIDATE));
	srepo_assert(sr_session_get_ds(session) != datastore);
	srepo_assert(diff_tree);

	sr_data_t *       left;
	sr_datastore_t    orig;
	sr_data_t *       right;
	sr_error_t        ret;
	LY_ERR            err;

	ret = srepo_dat_load_data(session, "/*", 0, 0, &left);
	if (ret != SR_ERR_OK)
		return ret;

	orig = sr_session_get_ds(session);
	srepo_switch_dstore(session, datastore);
	ret = srepo_dat_load_data(session, "/*", 0, 0, &right);
	srepo_switch_dstore(session, orig);
	if (ret != SR_ERR_OK)
		goto free_left;

	err = lyd_diff_siblings(left->tree, right->tree, 0, diff_tree);
	srepo_assert(err != LY_EINVAL);
	if (err == LY_SUCCESS) {
		ret = SR_ERR_OK;
		goto free_right;
	}

	if (err == LY_EMEM)
		srepo_abort();

	ret = srepo_ly_error(err);

free_right:
	srepo_dat_release_data(right);
free_left:
	srepo_dat_release_data(left);

	return ret;
}

sr_error_t
srepo_config_has_diff(sr_session_ctx_t * session, sr_datastore_t datastore)
{
	srepo_assert(session);
	srepo_assert(!srepo_has_changes(session));
	srepo_assert((sr_session_get_ds(session) == SR_DS_STARTUP) ||
	             (sr_session_get_ds(session) == SR_DS_RUNNING) ||
	             (sr_session_get_ds(session) == SR_DS_CANDIDATE));
	srepo_assert((datastore == SR_DS_STARTUP) ||
	             (datastore == SR_DS_RUNNING) ||
	             (datastore == SR_DS_CANDIDATE));
	srepo_assert(sr_session_get_ds(session) != datastore);

	sr_error_t        err;
	struct lyd_node * diff;

	err = srepo_diff_config(session, datastore, &diff);
	if (err != SR_ERR_OK)
		return err;

	if (!diff)
		return SR_ERR_NOT_FOUND;

	srepo_dat_free_tree(diff);

	return SR_ERR_OK;
}

sr_error_t
srepo_replace_config(sr_session_ctx_t * session,
                     const char *       module,
                     struct lyd_node *  tree)
{
	srepo_assert(session);
	srepo_assert((sr_session_get_ds(session) == SR_DS_STARTUP) ||
	             (sr_session_get_ds(session) == SR_DS_RUNNING) ||
	             (sr_session_get_ds(session) == SR_DS_CANDIDATE));
	srepo_assert(module);
	srepo_assert(module[0]);
	srepo_assert(tree);

	sr_error_t err;

	err = sr_replace_config(session, module, tree, 0);
	if (err == SR_ERR_OK)
		return SR_ERR_OK;

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

sr_error_t
srepo_copy_config(sr_session_ctx_t * session,
                  const char *       module,
                  sr_datastore_t     datastore)
{
	srepo_assert(session);
	srepo_assert((sr_session_get_ds(session) == SR_DS_STARTUP) ||
	             (sr_session_get_ds(session) == SR_DS_RUNNING) ||
	             (sr_session_get_ds(session) == SR_DS_CANDIDATE));
	srepo_assert((datastore == SR_DS_STARTUP) ||
	             (datastore == SR_DS_RUNNING) ||
	             (datastore == SR_DS_CANDIDATE));
	srepo_assert(sr_session_get_ds(session) != datastore);

	sr_error_t err;

	err = sr_copy_config(session, module, datastore, 0);
	if (err == SR_ERR_OK) {
		srepo_assert(session);
		return SR_ERR_OK;
	}

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

sr_error_t
srepo_session_start(sr_conn_ctx_t *     connection,
                    sr_datastore_t      datastore,
                    sr_session_ctx_t ** session)
{
	srepo_assert(connection);
	srepo_assert((datastore == SR_DS_STARTUP) ||
	             (datastore == SR_DS_RUNNING) ||
	             (datastore == SR_DS_CANDIDATE) ||
	             (datastore == SR_DS_OPERATIONAL) ||
	             (datastore == SR_DS_FACTORY_DEFAULT));
	srepo_assert(session);

	sr_error_t err;

	err = sr_session_start(connection, datastore, session);
	if (err == SR_ERR_OK) {
		srepo_assert(session);
		return SR_ERR_OK;
	}

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

sr_error_t
srepo_session_stop(sr_session_ctx_t * session)
{
	srepo_assert(session);
	srepo_assert((sr_session_get_ds(session) == SR_DS_STARTUP) ||
	             (sr_session_get_ds(session) == SR_DS_RUNNING) ||
	             (sr_session_get_ds(session) == SR_DS_CANDIDATE) ||
	             (sr_session_get_ds(session) == SR_DS_OPERATIONAL) ||
	             (sr_session_get_ds(session) == SR_DS_FACTORY_DEFAULT));

	sr_error_t err;

	err = sr_session_stop(session);
	if (err == SR_ERR_OK)
		return SR_ERR_OK;

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

sr_error_t
srepo_connect(sr_conn_ctx_t ** connection)
{
	srepo_assert(connection);

	sr_error_t err;

	err = sr_connect(SR_CONN_DEFAULT, connection);
	if (err == SR_ERR_OK) {
		srepo_assert(connection);
		return SR_ERR_OK;
	}

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

sr_error_t
srepo_disconnect(sr_conn_ctx_t * connection)
{
	srepo_assert(connection);

	sr_error_t err;

	err = sr_disconnect(connection);
	if (err == SR_ERR_OK)
		return SR_ERR_OK;

	srepo_assert(err != SR_ERR_INVAL_ARG);
	if (err == SR_ERR_NO_MEMORY)
		srepo_abort();

	return err;
}

#if defined(CONFIG_SREPO_PRINT)

sr_error_t
srepo_open_stdio_print(struct ly_out ** printer, FILE * stdio)
{
	srepo_assert(printer);
	srepo_assert(stdio);

	LY_ERR ret;

	ret = ly_out_new_file(stdio, printer);
	srepo_assert(ret != LY_EINVAL);
	if (ret == LY_EMEM)
		srepo_abort();

	return srepo_ly_error(ret);
}

sr_error_t
srepo_open_fd_print(struct ly_out ** printer, int fd)
{
	srepo_assert(printer);
	srepo_assert(fd >= 0);

	LY_ERR ret;

	ret = ly_out_new_fd(fd, printer);
	srepo_assert(ret != LY_EINVAL);
	if (ret == LY_EMEM)
		srepo_abort();

	return srepo_ly_error(ret);
}

#endif /* defined(CONFIG_SREPO_PRINT) */
