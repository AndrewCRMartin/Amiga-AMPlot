/* Macros in Lua: run as ARexx macros are (shim_rexx.c), on Lua 5.x
 * instead of Regina REXX. A macro file whose name ends in ".lua", or
 * whose first line is a "#!" line naming lua, is run here; any other
 * macro is Rexx (shim_regina.c).
 *
 * A Lua macro sees what an ARexx macro saw, in Lua's terms:
 *
 *   command(...)        sends a command to the current host (its
 *                       arguments, joined by spaces: command("PEN", 2)
 *                       sends "PEN 2"); returns rc and the result
 *                       string (nil if none), and sets the globals RC
 *                       and RESULT, as ARexx did. Variables the host
 *                       sets (GETVAR NDATA n sets n) become globals:
 *                       numbers if they are numbers, else strings; a
 *                       name such as P.3 is element 3 of the table P.
 *   address([host])     sets the current host (as ADDRESS), returning
 *                       the one before; with no argument, returns it.
 *                       At first it is the host that ran the macro
 *                       ("AMPlot.1"). The hosts COMMAND, SYSTEM, PATH
 *                       and CMD are the shell.
 *   getclip(name)       the value in the clip list, or nil
 *   setclip(name[, v])  sets it, or removes it if there is no value
 *   arg, ...            the arguments: for a macro, its argument
 *                       string (arg[1]); arg[0] is the file
 *   return value        a number is the macro's return code (and its
 *                       result), a string its result, as Rexx's EXIT
 *   os.exit([n])        ends the macro (not the program) with code n
 *
 * Lua's error messages appear on stderr; the macro then fails with
 * SHIM_LUA_ERROR.
 *
 * Compiled on its own, without amiga_compat.h, like shim_regina.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "shim_rexx.h"

#ifdef SHIM_HAVE_LUA

#include <lua.h>
#include <lualib.h>
#include <lauxlib.h>

/* The registry keys of the current host, and of os.exit's mark */
static const char HOST_KEY[] = "shim_arexx_host";
static const char EXIT_KEY[] = "shim_arexx_exit";

/* Environments that are the shell */
static int shell_env(const char *env)
{
   static const char *const own[] = { "COMMAND", "SYSTEM", "PATH", "CMD",
                                      NULL };
   int i;
   for(i = 0; own[i]; i++)
      if(!strcasecmp(env, own[i])) return(1);
   return(0);
}

/* Push a value from the host: a number if it is one, else a string */
static void push_value(lua_State *L, const char *value, long length)
{
   size_t r = length > 0 ? lua_stringtonumber(L, value) : 0;

   if(r == (size_t)length + 1) return;       /* all of it was a number */
   if(r) lua_pop(L, 1);                      /* only up to a NUL       */
   lua_pushlstring(L, value, (size_t)length);
}

/* SetRexxVar() from the host: set a global (P.3: element 3 of P) */
static void setvar(void *ctx, const char *name, const char *value,
                   long length)
{
   lua_State  *L   = ctx;
   const char *dot = strchr(name, '.');

   if(!dot)
   {
      push_value(L, value, length);
      lua_setglobal(L, name);
      return;
   }
   lua_pushlstring(L, name, (size_t)(dot - name));     /* its name    */
   if(lua_getglobal(L, lua_tostring(L, -1)) != LUA_TTABLE)  /* the table */
   {
      lua_pop(L, 1);
      lua_newtable(L);
      lua_pushvalue(L, -1);
      lua_setglobal(L, lua_tostring(L, -3));
   }
   if(lua_stringtonumber(L, dot + 1) == 0)               /* the key     */
      lua_pushstring(L, dot + 1);
   push_value(L, value, length);
   lua_settable(L, -3);
   lua_pop(L, 2);                                        /* table, name */
}

/* command(...): rc, result */
static int l_command(lua_State *L)
{
   luaL_Buffer b;
   const char *env, *cmd;
   char       *result = NULL;
   long        rc = 0;
   int         i, n = lua_gettop(L);

   luaL_buffinit(L, &b);
   for(i = 1; i <= n; i++)
   {
      if(i > 1) luaL_addchar(&b, ' ');
      luaL_tolstring(L, i, NULL);
      luaL_addvalue(&b);
   }
   luaL_pushresult(&b);
   cmd = lua_tostring(L, -1);

   lua_getfield(L, LUA_REGISTRYINDEX, HOST_KEY);
   env = lua_tostring(L, -1);
   if(!env) env = "COMMAND";

   if(shim_rexx_command(env, cmd, &rc, &result, setvar, L)
      == SHIM_RXC_NOHOST)
   {
      if(shell_env(env))
      {
         int status = system(cmd);
         rc = (status == -1) ? -1 : (status & 0xFF00) ? (status >> 8)
                                                      : status;
      }
      else
      {
         /* As ARexx: "Host environment not found" */
         fprintf(stderr, "Lua: host environment not found: %s\n", env);
         rc = -13;
      }
   }

   lua_pushinteger(L, rc);
   lua_setglobal(L, "RC");
   if(rc == 0 && result) lua_pushstring(L, result);
   else                  lua_pushnil(L);
   lua_setglobal(L, "RESULT");
   free(result);

   lua_pushinteger(L, rc);
   lua_getglobal(L, "RESULT");
   return(2);
}

/* address([host]): the host before */
static int l_address(lua_State *L)
{
   lua_getfield(L, LUA_REGISTRYINDEX, HOST_KEY);
   if(lua_gettop(L) > 1)
   {
      luaL_checkstring(L, 1);
      lua_pushvalue(L, 1);
      lua_setfield(L, LUA_REGISTRYINDEX, HOST_KEY);
   }
   return(1);
}

static int l_getclip(lua_State *L)
{
   char *value = shim_rexx_getclip(luaL_checkstring(L, 1));
   if(value) lua_pushstring(L, value);
   else      lua_pushnil(L);
   free(value);
   return(1);
}

static int l_setclip(lua_State *L)
{
   const char *name = luaL_checkstring(L, 1);
   const char *value = lua_isnoneornil(L, 2) ? NULL
                                             : luaL_tolstring(L, 2, NULL);
   shim_rexx_setclip(name, (value && *value) ? value : NULL);
   lua_pushboolean(L, 1);
   return(1);
}

/* os.exit([code]): ends the macro, not the program */
static int l_exit(lua_State *L)
{
   long code = 0;
   if(lua_isboolean(L, 1))      code = lua_toboolean(L, 1) ? 0 : 1;
   else if(!lua_isnoneornil(L, 1)) code = (long)luaL_checkinteger(L, 1);
   lua_newtable(L);                        /* the error: a marked table */
   lua_pushinteger(L, code);
   lua_setfield(L, -2, "code");
   lua_pushboolean(L, 1);
   lua_setfield(L, -2, EXIT_KEY);
   return(lua_error(L));
}

/* A traceback for an error, but not for os.exit() */
static int handler(lua_State *L)
{
   if(lua_istable(L, 1)) return(1);
   luaL_traceback(L, L, luaL_tolstring(L, 1, NULL), 1);
   return(1);
}

/* The chunk's value, as Rexx's EXIT gives it */
static void returned(lua_State *L, int idx, long *rc, char **result)
{
   const char *s;
   lua_Integer n;
   int         isnum;

   if(lua_isnoneornil(L, idx)) return;
   if(lua_type(L, idx) == LUA_TBOOLEAN)
   {
      *rc = lua_toboolean(L, idx) ? 0 : 1;
      return;
   }
   n = lua_tointegerx(L, idx, &isnum);
   if(isnum) *rc = (long)n;
   if((s = luaL_tolstring(L, idx, NULL)) != NULL) *result = strdup(s);
   lua_pop(L, 1);
}

int shim_lua_run(const char *path, const char *source,
                 int argc, const char *const *argv,
                 int function, const char *env,
                 long *rc, char **result)
{
   lua_State *L;
   int        i, r, top;

   (void)function;
   *rc     = 0;
   *result = NULL;
   if(!(L = luaL_newstate()))
   {
      fprintf(stderr, "Lua: not enough memory\n");
      return(SHIM_LUA_ERROR);
   }
   luaL_openlibs(L);

   lua_pushstring(L, env ? env : "COMMAND");
   lua_setfield(L, LUA_REGISTRYINDEX, HOST_KEY);
   lua_register(L, "command", l_command);
   lua_register(L, "address", l_address);
   lua_register(L, "getclip", l_getclip);
   lua_register(L, "setclip", l_setclip);
   lua_getglobal(L, "os");
   lua_pushcfunction(L, l_exit);
   lua_setfield(L, -2, "exit");
   lua_pop(L, 1);

   /* arg, as the lua command makes it */
   lua_createtable(L, argc, 1);
   lua_pushstring(L, path);
   lua_rawseti(L, -2, 0);
   for(i = 0; i < argc; i++)
   {
      lua_pushstring(L, argv[i]);
      lua_rawseti(L, -2, i + 1);
   }
   lua_setglobal(L, "arg");

   lua_pushcfunction(L, handler);
   top = lua_gettop(L);
   r = source ? luaL_loadbuffer(L, source, strlen(source), path)
              : luaL_loadfile(L, path);      /* skips a "#!" line */
   if(r == LUA_OK)
   {
      for(i = 0; i < argc; i++) lua_pushstring(L, argv[i]);
      r = lua_pcall(L, argc, 1, top);
   }

   if(r == LUA_OK)
      returned(L, -1, rc, result);
   else if(lua_istable(L, -1))               /* os.exit() */
   {
      lua_getfield(L, -1, "code");
      *rc = (long)lua_tointeger(L, -1);
      r = LUA_OK;
   }
   else
      fprintf(stderr, "Lua error: %s\n",     /* names the file and line */
              lua_tostring(L, -1) ? lua_tostring(L, -1) : "(no message)");

   lua_close(L);
   return(r == LUA_OK ? 0 : SHIM_LUA_ERROR);
}

#else /* !SHIM_HAVE_LUA */

int shim_lua_run(const char *path, const char *source,
                 int argc, const char *const *argv,
                 int function, const char *env,
                 long *rc, char **result)
{
   (void)source; (void)argc; (void)argv; (void)function; (void)env;
   fprintf(stderr, "Lua macros are not available (AMPlot was built "
           "without Lua): %s\n", path);
   *rc     = 0;
   *result = NULL;
   return(SHIM_LUA_ERROR);
}

#endif /* SHIM_HAVE_LUA */
