#ifndef _SREPO_SCHEMA_H
#define _SREPO_SCHEMA_H

#include <srutils/srepo/common.h>
#include <srutils/srepo/xpath.h>

/******************************************************************************
 * Libyang (compiled) schema node handling.
 ******************************************************************************/

static inline __srepo_nonull(1) __returns_nonull __warn_result
const char *
srepo_sch_node_name(const struct lysc_node * node)
{
	srepo_assert(node);
	srepo_assert(srepo_xpath_validate_node(node->name) > 0);

	return node->name;
}

extern ssize_t
srepo_sch_node_name_with_pref(
	const struct lysc_node * node,
	char                     name[SREPO_XPATH_NODE_SIZE])
	__srepo_nonull(1, 2) __srepo_export;

static inline __srepo_nonull(1) __warn_result
uint16_t
srepo_sch_node_type(const struct lysc_node * node)
{
	srepo_assert(node);

	return node->nodetype;
}

static inline __returns_nonull __warn_result
const char *
srepo_sch_node_type_str(uint16_t nodetype)
{
	return lys_nodetype2str(nodetype);
}

static inline __srepo_nonull(1) __warn_result
uint16_t
srepo_sch_conf_flags(const struct lysc_node * node)
{
	srepo_assert(node);

	return node->flags & LYS_CONFIG_MASK;
}

static inline __srepo_nonull(1) __warn_result
uint16_t
srepo_sch_status_flags(const struct lysc_node * node)
{
	srepo_assert(node);

	return node->flags & LYS_STATUS_MASK;
}

static inline __srepo_nonull(1) __warn_result
bool
srepo_sch_is_mandatory(const struct lysc_node * node)
{
	srepo_assert(node);

	return node->flags & LYS_MAND_TRUE;
}

static inline __srepo_nonull(1) __warn_result
bool
srepo_sch_is_key(const struct lysc_node * node)
{
	srepo_assert(node);

	return lysc_is_key(node);
}

static inline __srepo_nonull(1) __warn_result
const struct lysc_node *
srepo_sch_node_parent(const struct lysc_node * node)
{
	srepo_assert(node);

STROLL_IGNORE_WARN("-Wnonnull-compare")
	return lysc_data_parent(node);
STROLL_RESTORE_WARN
}

static inline __srepo_nonull(1) __warn_result
const struct lysc_node *
srepo_sch_node_child(const struct lysc_node * node)
{
	srepo_assert(node);

	return lysc_node_child(node);
}

extern char *
srepo_sch_node_path(const struct lysc_node * node)
	__srepo_nonull(1) __returns_nonull __warn_result __srepo_export;

static inline __srepo_nonull(1) __warn_result
const char *
srepo_sch_leaf_dflt(const struct lysc_node_leaf * leaf)
{
	srepo_assert(leaf);
	srepo_assert(srepo_sch_node_type((const struct lysc_node *)leaf) ==
	             LYS_LEAF);

	return leaf->dflt.str;
}

extern sr_error_t
srepo_sch_validate_value(const struct lysc_node *  node,
                         const struct lyd_node *   context_node,
                         const char *              value,
                         size_t                    length,
                         const struct lysc_type ** type)
	__srepo_nonull(1, 3) __warn_result __srepo_export;

/******************************************************************************
 * Searching / browsing YANG (compiled) schema nodes / trees.
 ******************************************************************************/

/* Iterate over each (compiled) schema node child. */
#define srepo_sch_foreach_child(_node, _child) \
	LY_LIST_FOR(srepo_sch_node_child(_node), _child)

typedef int srepo_sch_visit_fn(const struct lysc_node *,
                               enum srepo_walk_event,
                               void *);

/**
 * Perform a depth first traversal of the Yang (compiled) schema tree given in
 * argument.
 */
extern sr_error_t
srepo_sch_walk_tree(const struct lysc_node * tree,
                    srepo_sch_visit_fn *     visit,
                    void *                   data)
	__srepo_nonull(1, 2) __srepo_export;

#if defined(CONFIG_SREPO_PRINT)

/**
 * Print YANG specification for the libyang schema tree given in argument
 * according to RFC 7950.
 *
 * When given as `true', the `nosub' argument requests the printing of the
 * YANG top-level `module' statement only, i.e., do not print the module's
 * sub-statements.
 */

extern sr_error_t
srepo_sch_print_node_yang(struct ly_out *          printer,
                          const struct lysc_node * tree,
                          bool                     nosub)
	__srepo_nonull(1, 2) __srepo_export;

extern sr_error_t
srepo_sch_print_node_yang_stdio(FILE *                   stdio,
                                const struct lysc_node * tree,
                                bool                     nosub)
	__srepo_nonull(1, 2) __srepo_export;

extern sr_error_t
srepo_sch_print_node_yang_fd(int                      fd,
                             const struct lysc_node * tree,
                             bool                     nosub)
	__srepo_nonull(2) __srepo_export;

/**
 * Print the YANG tree diagram for the libyang schema node given in argument
 * according to RFC 8340.
 */
extern sr_error_t
srepo_sch_print_node_diag(struct ly_out *          printer,
                          const struct lysc_node * tree,
                          unsigned int             cols_nr)
	__srepo_nonull(1, 2) __srepo_export;

extern sr_error_t
srepo_sch_print_node_diag_stdio(FILE *                   stdio,
                                const struct lysc_node * tree,
                                unsigned int             cols_nr)
	__srepo_nonull(1, 2) __srepo_export;

extern sr_error_t
srepo_sch_print_node_diag_fd(int                      fd,
                             const struct lysc_node * tree,
                             unsigned int             cols_nr)
	__srepo_nonull(2) __srepo_export;

#endif /* defined(CONFIG_SREPO_PRINT) */

static inline __srepo_nonull(1, 2)
const struct lysc_node *
srepo_sch_find_node(const struct lysc_node * tree, const char * path)
{
	srepo_assert(tree);
	srepo_assert(srepo_xpath_validate(path) > 0);

	return lys_find_path(NULL, tree, path, 0);
}

/******************************************************************************
 * Loading Yang data from (compiled) schema nodes.
 ******************************************************************************/

/**
 * Load a (possibly partial) subtree identified thanks to a schema node.
 */
extern sr_error_t
srepo_sch_load_data(sr_session_ctx_t *       session,
                    const struct lysc_node * node,
                    unsigned int             depth,
                    sr_get_oper_flag_t       flags,
                    sr_data_t **             data)
	__srepo_nonull(1, 2, 5) __srepo_export;

/**
 * Load an entire data subtree identified thanks to a schema node.
 */
extern sr_error_t
srepo_sch_load_subtree(sr_session_ctx_t *       session,
                       const struct lysc_node * node,
                       sr_data_t **             data)
	__srepo_nonull(1, 2, 3) __srepo_export;

/**
 * Load a single data node identified thanks to a schema node.
 */
extern sr_error_t
srepo_sch_load_node(sr_session_ctx_t *       session,
                    const struct lysc_node * node,
                    sr_data_t **             data)
	__srepo_nonull(1, 2, 3) __srepo_export;

/******************************************************************************
 * Libyang (compiled) schema extension handling.
 ******************************************************************************/

/**
 * Iterate over extension instances.
 *
 * @param[in]    _ext_array  a libyang @ref sizedarrays of ::lysc_ext_instance
 *                           extension instance structures
 * @param[inout] _ext        pointer to the current ::lysc_ext_instance
 *                           extension instance structure
 */
#define srepo_sch_foreach_extension(_ext_array, _ext) \
	LY_ARRAY_FOR(_ext_array, struct lysc_ext_instance, _ext)

/**
 * Tell wether the given extension instance is one of our own `cli-extension`
 * extension directives or not.
 *
 * @param[in] extension  pointer to the extension instance to test
 * @param[in] identifier extension directive
 *
 * When installed and enabled, the cli extension plugin implements support for 
 * YANG syntax extensions defined into the `cli-extension.yang` module.
 *
 * This function tests wether or not the extension instance given as @p
 * extension is a `cli-extension` defined statement and which identifier is
 * given as @p identifier.
 */
extern bool
srepo_sch_is_extension(const struct lysc_ext_instance * extension,
                       const char *                     identifier)
	__srepo_nonull(1, 2) __srepo_export;

/******************************************************************************
 * Libyang modules / features handling.
 ******************************************************************************/

extern sr_error_t
srepo_sch_feature_status(const struct lys_module * module,
                         const char *              feature,
                         bool *                    enabled)
	__srepo_nonull(1, 2, 3) __srepo_export;

static inline __srepo_nonull(1) __returns_nonull __warn_result
char *
srepo_sch_module_path(const struct lys_module * module)
{
	srepo_assert(module);
	srepo_assert(module->name[0]);

	char *  path;
	ssize_t len __unused;

	len = srepo_xpath_createf(&path, "/%s", module->name);
	srepo_assert(len > 0);

	return path;
}

#if defined(CONFIG_SREPO_PRINT)

/**
 * Print YANG specification for the libyang module which name is given in
 * argument according to RFC 7950.
 *
 * When given as `true', the `nosub' argument requests the printing of the
 * YANG top-level `module' statement only, i.e., do not print the module's
 * sub-statements.
 */
extern sr_error_t
srepo_sch_print_module_yang(struct ly_out *           printer,
                            const struct lys_module * module,
                            bool                      nosub)
	__srepo_nonull(1, 2) __srepo_export;

extern sr_error_t
srepo_sch_print_module_yang_stdio(FILE *                    stdio,
                                  const struct lys_module * module,
                                  bool                      nosub)
	__srepo_nonull(1, 2) __srepo_export;

extern sr_error_t
srepo_sch_print_module_yang_fd(int                       fd,
                               const struct lys_module * module,
                               bool                      nosub)
	__srepo_nonull(2) __srepo_export;

/**
 * Print the YANG tree diagram for the libyang module which name is given in
 * argument according to RFC 8340.
 */
extern sr_error_t
srepo_sch_print_module_diag(struct ly_out *           printer,
                            const struct lys_module * module,
                            unsigned int              cols_nr)
	__srepo_nonull(1, 2) __srepo_export;

extern sr_error_t
srepo_sch_print_module_diag_stdio(FILE *                    stdio,
                                  const struct lys_module * module,
                                  unsigned int              cols_nr)
	__srepo_nonull(1, 2) __srepo_export;

extern sr_error_t
srepo_sch_print_module_diag_fd(int                       fd,
                               const struct lys_module * module,
                               unsigned int              cols_nr)
	__srepo_nonull(2) __srepo_export;

#endif /* defined(CONFIG_SREPO_PRINT) */

extern const struct lys_module *
srepo_sch_next_module(const struct ly_ctx * context, unsigned int * index)
	__srepo_nonull(1, 2) __srepo_export;

/**
 * Iterate over YANG implemented modules, skipping sysrepo / libyang internal
 * ones.
 *
 * Return compiled and (features) implemented, i.e. completely resolved modules
 * with top-level data node or extension instances only.
 */
#define srepo_sch_foreach_module(_context, _index, _module) \
	for ((_index) = 0, \
	     (_module) = srepo_sch_next_module(_context, &(_index)); \
	     _module; \
	     (_module) = srepo_sch_next_module(_context, &(_index)))

/*
 * Perform a depth first traversal for the Libyang (compiled) schema tree of the
 * module given in argument.
 */
extern sr_error_t
srepo_sch_walk_module(const struct lys_module * module,
                      srepo_sch_visit_fn *      visit,
                      void *                    data)
	__srepo_nonull(1, 2) __srepo_export;

/**
 * Return YANG implemented module given by name, excluding sysrepo / libyang
 * internal ones.
 */
extern const struct lys_module *
srepo_sch_find_module(const struct ly_ctx * context, const char * module)
	__srepo_nonull(1, 2) __srepo_export;

/******************************************************************************
 * YANG schema path manipulations.
 ******************************************************************************/

extern ssize_t
srepo_sch_join_path(char *                     path,
                    const struct lys_module ** module,
                    const struct lysc_node *   node,
                    size_t                     size)
	__srepo_nonull(1, 2, 3) __srepo_export;

extern ssize_t
srepo_sch_fill_path_pred(char *                    path,
                         const struct lysc_node *  node,
                         const char *              value,
                         size_t                    size)
	__srepo_nonull(1, 2, 3) __srepo_export;

struct srepo_sch_path {
	unsigned int              cnt;
	unsigned int              nr;
	const struct lysc_node ** atoms;
};

#define SREPO_PATH_ATOM_MAX \
	((SREPO_XPATH_SIZE - 1) / 2U)

#define srepo_sch_assert_path(_path) \
	srepo_assert(_path); \
	srepo_assert((_path)->nr <= SREPO_PATH_ATOM_MAX); \
	srepo_assert((_path)->cnt <= (_path)->nr); \
	srepo_assert((_path)->atoms)

#define srepo_sch_foreach_path_atom(_path, _cnt, _atom) \
	for (_cnt = 0; \
	     (_cnt < (_path)->cnt) && (_atom = (_path)->atoms[_cnt], true); \
	     _cnt++)

static inline __srepo_nonull(1)
unsigned int
srepo_sch_path_atom_count(const struct srepo_sch_path * path)
{
	srepo_sch_assert_path(path);

	return path->cnt;
}

extern int
srepo_sch_push_path_atom(struct srepo_sch_path *  path,
                         const struct lysc_node * atom)
	__srepo_nonull(1, 2) __srepo_export;

extern void
srepo_sch_invert_path(struct srepo_sch_path * path)
	__srepo_nonull(1) __srepo_export;

extern char *
srepo_sch_path_string(const struct srepo_sch_path * path)
	__srepo_nonull(1) __srepo_export;

extern void
srepo_sch_init_path(struct srepo_sch_path * path)
	__srepo_nonull(1) __srepo_export;

extern void
srepo_sch_init_path_from_node(struct srepo_sch_path *  path,
                              const struct lysc_node * node)
	__srepo_nonull(1, 2) __srepo_export;

static inline __srepo_nonull(1)
void
srepo_sch_fini_path(struct srepo_sch_path * path)
{
	srepo_sch_assert_path(path);

	srepo_free(path->atoms);
}

/******************************************************************************
 * Logging YANG schema nodes.
 ******************************************************************************/

#if defined(CONFIG_SREPO_LOG)

extern void
srepo_sch_vlog_node(const struct lysc_node * __restrict node,
                    enum elog_severity                  severity,
                    const char * __restrict             prefix,
                    const char * __restrict             format,
                    va_list                             args)
	__srepo_nonull(1, 3, 4) __printf(4, 0) __srepo_export;


static inline __srepo_nonull(1, 3, 4) __printf(4, 5)
void
srepo_sch_log_node(const struct lysc_node * __restrict node,
                   enum elog_severity                  severity,
                   const char * __restrict             prefix,
                   const char * __restrict             format,
                   ...)
{
	srepo_assert(node);
	srepo_assert(prefix);
	srepo_assert(format);
	srepo_assert(format[0]);

	if (srepo_logger) {
		va_list args;

		va_start(args, format);
		srepo_sch_vlog_node(node, severity, prefix, format, args);
		va_end(args);
	}
}

extern void
srepo_sch_vlog_sess_node(const sr_session_ctx_t * __restrict session,
                         const struct lysc_node * __restrict node,
                         enum elog_severity                  severity,
                         const char * __restrict             prefix,
                         const char * __restrict             format,
                         va_list                             args)
	__srepo_nonull(1, 2, 4, 5) __printf(5, 0) __srepo_export;


static inline __srepo_nonull(1, 2, 4, 5) __printf(5, 6)
void
srepo_sch_log_sess_node(const sr_session_ctx_t * __restrict session,
                        const struct lysc_node * __restrict node,
                        enum elog_severity                  severity,
                        const char * __restrict             prefix,
                        const char * __restrict             format,
                        ...)
{
	srepo_assert(session);
	srepo_assert(node);
	srepo_assert(prefix);
	srepo_assert(format);
	srepo_assert(format[0]);

	if (srepo_logger) {
		va_list args;

		va_start(args, format);
		srepo_sch_vlog_sess_node(session,
		                         node,
		                         severity,
		                         prefix,
		                         format,
		                         args);
		va_end(args);
	}
}

#endif /* defined(CONFIG_SREPO_LOG) */

#endif /* _SREPO_SCHEMA_H */
