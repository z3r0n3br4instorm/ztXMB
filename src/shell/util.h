/* Assets, configuration, a small JSON reader, worker jobs, subprocesses. */
#ifndef ZRN_XMB_UTIL_H
#define ZRN_XMB_UTIL_H
#include <glib.h>
#include <stdbool.h>

/* ---- assets: first hit in the contract's search order ---- */
char *asset_path(const char *rel);          /* NULL when missing; g_free */
char *asset_role(const char *role);         /* path of a role in manifest.json */
void asset_set_dir(const char *dir);        /* --assets; "" = none at all */

/* ---- configuration: ~/.config/zrn-xmb/shell.conf ---- */
void config_load(void);
const char *xmb_theme_active(void);  /* "4.92", "0.90-hybrid", or "0.90-classic" (cached at launch) */
bool xmb_theme_is_090(void);         /* true when running 0.90-hybrid or 0.90-classic */
char *config_str(const char *key, const char *def);   /* g_free */
int config_int(const char *key, int def);
void config_set_str(const char *key, const char *val);
void config_set_int(const char *key, int val);

/* ---- JSON ---- */
typedef enum { J_NULL, J_BOOL, J_NUM, J_STR, J_ARR, J_OBJ } JType;
typedef struct Json Json;
struct Json {
    JType type;
    double num;          /* also for J_BOOL */
    char *str;
    char *key;           /* when inside an object */
    GPtrArray *kids;     /* Json*, for arrays and objects */
};
Json *json_parse(const char *text);         /* NULL on a syntax error */
Json *json_load(const char *path);
/* Tool output: one JSON value per line, or one array. Never NULL. */
Json *json_records(const char *text);
bool json_true(const Json *obj, const char *key);
void json_free(Json *j);
void json_quote(GString *out, const char *s);   /* appends s as a JSON string */
const Json *json_get(const Json *obj, const char *key);
const char *json_str(const Json *obj, const char *key, const char *def);
double json_num(const Json *obj, const char *key, double def);

/* ---- text ---- */
/* Strings of the user interface: strings/en.json may replace them;
 * id is "<resource>/<string id>". */
const char *tr(const char *id, const char *def);

/* ---- worker threads ---- */
typedef void (*JobFn)(void *data);
/* work runs on a worker thread, done on the main thread afterwards. */
void job_run(JobFn work, JobFn done, void *data);
int jobs_pending(void);

/* ---- subprocesses, never through a shell ---- */
typedef void (*ProcDone)(bool ok, const char *out, void *user);
/* Runs argv, collects at most 1 MiB of stdout, kills it after timeout_ms.
 * done is always called once, from the main loop. */
void proc_run(const char *const *argv, int timeout_ms, ProcDone done, void *user);
/* The same for commands that change something: skipped with --dry-run. */
void proc_change(const char *const *argv, int timeout_ms, ProcDone done, void *user);
int procs_pending(void);
/* True if this command must not run because of --dry-run; it is printed then. */
bool proc_pretend(const char *const *argv);
#ifdef __APPLE__
void mac_environment(void);                 /* before anything else: PATH and character set */
#endif
bool have_program(const char *name);        /* cached PATH lookup */
#define ARGV(...) ((const char *const[]){__VA_ARGS__, NULL})

char *read_file_line(const char *path);     /* trimmed first line or NULL */
/* ok of the exit code, and no {"ok": false} in the last line. */
bool proc_said_ok(bool ok, const char *out);
/* What a failed tool said: its "error" field or its plain text. */
const char *proc_error(const char *out, const char *fallback);

#endif
