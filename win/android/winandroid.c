/* NetHack 5.0  winandroid.c */
/* Android window port - JNI bridge to ForkFront Java UI */

#include <string.h>
#include <errno.h>
#include <jni.h>
#include <ctype.h>
#include <android/log.h>

#include "hack.h"
#include "func_tab.h"   /* for extended commands */
#include "dlb.h"

void write_save_meta(void); /* androidmain.c */
void and_game_summary(char *, char *);

/*
 * Input buffer: Java pushes characters here; nhgetch() pops them.
 * Used for macro/script replay and for feeding strings to getlin().
 */
#define INPUT_BUFFER_SIZE 256
static char and_input_buffer[INPUT_BUFFER_SIZE];
static int  and_input_buffer_pos = 0;

static int
and_input_buffer_is_empty(void)
{
    return and_input_buffer_pos <= 0;
}

static void
and_input_buffer_push(char c)
{
    if (and_input_buffer_pos < INPUT_BUFFER_SIZE - 1)
        and_input_buffer[and_input_buffer_pos++] = c;
}

static char
and_input_buffer_pop(void)
{
    char c = '\0';
    if (and_input_buffer_pos > 0) {
        c = and_input_buffer[0];
        memmove(and_input_buffer, and_input_buffer + 1,
                (size_t) --and_input_buffer_pos);
    }
    return c;
}

static char *
and_input_buffer_pop_all(void)
{
    static char buf[INPUT_BUFFER_SIZE];
    memcpy(buf, and_input_buffer, (size_t) and_input_buffer_pos);
    buf[and_input_buffer_pos] = '\0';
    and_input_buffer_pos = 0;
    return buf;
}

/* Prepares the extended command with this name: and_get_ext_cmd() takes the
   name from the input buffer.  Returns the key that runs the command, or 0
   if the game is not waiting for one: the letters of the name would be read
   as commands.  Called on the engine thread. */
JNIEXPORT jint JNICALL
Java_com_tbd_forkfront_engine_NetHackIO_PrepareExtCmd(JNIEnv *env,
                                                      jobject thiz UNUSED,
                                                      jstring name)
{
    const char *pChars;

    if (program_state.gameover || !program_state.something_worth_saving
        || program_state.input_state != commandInp)
        return 0;

    pChars = (*env)->GetStringUTFChars(env, name, 0);
    if (pChars) {
        int i;
        for (i = 0; pChars[i]; i++)
            and_input_buffer_push(pChars[i]);
        (*env)->ReleaseStringUTFChars(env, name, pChars);
    }
    return extcmd_initiator();
}

/* -------------------------------------------------------------------------
 * Forward declarations
 * ---------------------------------------------------------------------- */

static void and_init_nhwindows(int *, char **);
static void and_player_selection(void);
static void and_askname(void);
static void and_get_nh_event(void);
static void and_exit_nhwindows(const char *);
static void and_suspend_nhwindows(const char *);
static void and_resume_nhwindows(void);
static winid and_create_nhwindow(int);
static void and_clear_nhwindow(winid);
static void and_display_nhwindow(winid, boolean);
static void and_destroy_nhwindow(winid);
static void and_curs(winid, int, int);
static void and_putstr(winid, int, const char *);
static void and_putmixed(winid, int, const char *);
static void theme_sound(const char *);
static boolean message_is(const char *, const char *);
static void theme_sound_for_message(const char *);
static void and_display_file(const char *, boolean);
static void and_start_menu(winid, unsigned long);
static void and_add_menu(winid, const glyph_info *, const ANY_P *,
                         char, char, int, int, const char *, unsigned int);
static void and_end_menu(winid, const char *);
static int  and_select_menu(winid, int, MENU_ITEM_P **);
static char and_message_menu(char, int, const char *);
static void and_mark_synch(void);
static void and_wait_synch(void);
#ifdef CLIPPING
static void and_cliparound(int, int);
static boolean and_fire_target(void);
#endif
#ifdef POSITIONBAR
static void and_update_positionbar(char *);
#endif
static void and_print_glyph(winid, coordxy, coordxy,
                            const glyph_info *, const glyph_info *);
static void and_raw_print(const char *);
static void and_raw_print_bold(const char *);
static int  and_nhgetch(void);
static int  and_nh_poskey(coordxy *, coordxy *, int *);
static void and_nhbell(void);
static int  and_doprev_message(void);
static char and_yn_function(const char *, const char *, char);
static void and_getlin(const char *, char *);
static int  and_get_ext_cmd(void);
static void and_number_pad(int);
static void and_delay_output(void);
#ifdef CHANGE_COLOR
static void  and_change_color(int, long, int);
static char *and_get_color_string(void);
#endif
static void  and_outrip(winid, int, time_t);
static char *and_getmsghistory(boolean);
static void  and_putmsghistory(const char *, boolean);
static void  and_status_init(void);
static void  and_status_finish(void);
static void  and_status_enablefield(int, const char *, const char *, boolean);
static void and_status_update(int, genericptr_t, int, int, int,
                               unsigned long *);
static void  and_update_inventory(int);
static win_request_info *and_ctrl_nhwindow(winid, int, win_request_info *);

/* Forward declarations for functions defined later or elsewhere */
void save_msg(const char *);
int NetHackMain(int, char **);
void and_putstr_ex(winid, int, const char *, int, int);

/* -------------------------------------------------------------------------
 * window_procs registration
 * ---------------------------------------------------------------------- */

struct window_procs android_procs = {
    WPID(android),
    /* wincap */
    WC_COLOR | WC_HILITE_PET | WC_INVERSE | WC_TILED_MAP
        | WC_ASCII_MAP | WC_EIGHT_BIT_IN | WC_MOUSE_SUPPORT,
    /* wincap2 */
    WC2_HILITE_STATUS | WC2_FLUSH_STATUS | WC2_SELECTSAVED
        | WC2_SUPPRESS_HIST | WC2_EXTRASTATUS | WC2_SOFTKEYBOARD
        | WC2_FULLSCREEN,
    /* has_color */
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    and_init_nhwindows,
    and_player_selection,
    and_askname,
    and_get_nh_event,
    and_exit_nhwindows,
    and_suspend_nhwindows,
    and_resume_nhwindows,
    and_create_nhwindow,
    and_clear_nhwindow,
    and_display_nhwindow,
    and_destroy_nhwindow,
    and_curs,
    and_putstr,
    and_putmixed,
    and_display_file,
    and_start_menu,
    and_add_menu,
    and_end_menu,
    and_select_menu,
    and_message_menu,
    and_mark_synch,
    and_wait_synch,
#ifdef CLIPPING
    and_cliparound,
#endif
#ifdef POSITIONBAR
    and_update_positionbar,
#endif
    and_print_glyph,
    and_raw_print,
    and_raw_print_bold,
    and_nhgetch,
    and_nh_poskey,
    and_nhbell,
    and_doprev_message,
    and_yn_function,
    and_getlin,
    and_get_ext_cmd,
    and_number_pad,
    and_delay_output,
#ifdef CHANGE_COLOR
    and_change_color,
    and_get_color_string,
#endif
    and_outrip,
    genl_preference_update,
    and_getmsghistory,
    and_putmsghistory,
    and_status_init,
    and_status_finish,
    and_status_enablefield,
    and_status_update,
    genl_can_suspend_no,
    and_update_inventory,
    and_ctrl_nhwindow,
};

/* -------------------------------------------------------------------------
 * JNI state — cached environment and method IDs
 * ---------------------------------------------------------------------- */

static JNIEnv *jEnv;
static jclass  jApp;
static jobject jAppInstance;

static jmethodID jDebugLog;
static jmethodID jReceiveKey;
static jmethodID jReceivePosKey;
static jmethodID jCreateWindow;
static jmethodID jDisplayWindow;
static jmethodID jClearWindow;
static jmethodID jDestroyWindow;
static jmethodID jPutString;
static jmethodID jSetHealthColor;
static jmethodID jRedrawStatus;
static jmethodID jRawPrint;
static jmethodID jSetCursorPos;
static jmethodID jPrintTile;
static jmethodID jYNFunction;
static jmethodID jGetLine;
static jmethodID jStartMenu;
static jmethodID jAddMenu;
static jmethodID jEndMenu;
static jmethodID jSelectMenu;
static jmethodID jCliparound;
static jmethodID jDelayOutput;
static jmethodID jHighlightDPad;
static jmethodID jShowLog;
static jmethodID jSetUsername;
static jmethodID jSetNumPadOption;
static jmethodID jAskName;
static jmethodID jLoadSound;
static jmethodID jPlaySound;
static jmethodID jGetDumplogDir;
static jmethodID jStatusInit;
static jmethodID jStatusEnableField;
static jmethodID jStatusUpdate;
static jmethodID jStatusFinish;

static boolean restoring_msghistory;

/* -------------------------------------------------------------------------
 * Message history ring buffer
 * ---------------------------------------------------------------------- */

#define MSGHISTORY_SIZE 32
static char *msghistory[MSGHISTORY_SIZE];
static int   msghistory_idx;   /* next write position */
static int   msghistory_idx0;  /* current read position */

static int
add_msghistory_idx(int idx)
{
    return (idx + 1) % MSGHISTORY_SIZE;
}

/* -------------------------------------------------------------------------
 * Condition tracking (for coloured status display)
 * ---------------------------------------------------------------------- */

extern const char *status_fieldfmt[MAXBLSTATS];
extern char       *status_vals[MAXBLSTATS];
extern boolean     status_activefields[MAXBLSTATS];

static int           status_colors[MAXBLSTATS];
static unsigned long active_conditions;
static unsigned long *cond_hilites;

static const char *cond_names[] = {
    "Stone", "Slime", "Strngl", "FoodPois", "TermIll",
    "Blind", "Deaf", "Stun", "Conf", "Hallu",
    "Lev", "Fly", "Ride"
};
#define LEGACY_COND_COUNT 13 /* conditions the status flush loop knows about */

/* -------------------------------------------------------------------------
 * Helpers
 * ---------------------------------------------------------------------- */

/* IBM code page 437 as Unicode.  The Java side decodes text as UTF-8, but
   map symbols (IBMgraphics) and symbols embedded in text are still single
   CP437 bytes. */
static const unsigned short cp437_unicode[256] = {
    0x00A0, 0x263A, 0x263B, 0x2665, 0x2666, 0x2663, 0x2660, 0x2022,
    0x25D8, 0x25CB, 0x25D9, 0x2660, 0x2661, 0x266A, 0x266B, 0x2609,
    0x25BA, 0x25C4, 0x2195, 0x203C, 0x00B6, 0x00A7, 0x25AC, 0x2607,
    0x2191, 0x2193, 0x2192, 0x2190, 0x221F, 0x2194, 0x25B2, 0x25BC,
    0x0020, 0x0021, 0x0022, 0x0023, 0x0024, 0x0025, 0x0026, 0x0027,
    0x0028, 0x0029, 0x002A, 0x002B, 0x002C, 0x002D, 0x002E, 0x002F,
    0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037,
    0x0038, 0x0039, 0x003A, 0x003B, 0x003C, 0x003D, 0x003E, 0x003F,
    0x0040, 0x0041, 0x0042, 0x0043, 0x0044, 0x0045, 0x0046, 0x0047,
    0x0048, 0x0049, 0x004A, 0x004B, 0x004C, 0x004D, 0x004E, 0x004F,
    0x0050, 0x0051, 0x0052, 0x0053, 0x0054, 0x0055, 0x0056, 0x0057,
    0x0058, 0x0059, 0x005A, 0x005B, 0x005C, 0x005D, 0x005E, 0x005F,
    0x0060, 0x0061, 0x0062, 0x0063, 0x0064, 0x0065, 0x0066, 0x0067,
    0x0068, 0x0069, 0x006A, 0x006B, 0x006C, 0x006D, 0x006E, 0x006F,
    0x0070, 0x0071, 0x0072, 0x0073, 0x0074, 0x0075, 0x0076, 0x0077,
    0x0078, 0x0079, 0x007A, 0x007B, 0x007C, 0x007D, 0x007E, 0x2206,
    0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7,
    0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
    0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9,
    0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x20A3, 0x0192,
    0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA,
    0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
    0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556,
    0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510,
    0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F,
    0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567,
    0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B,
    0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580,
    0x03B1, 0x00DF, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4,
    0x03A6, 0x0398, 0x03A9, 0x03B4, 0x221E, 0x03C6, 0x25A0, 0x002B,
    0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248,
    0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x25A0, 0x00A0
};

/* length of the valid UTF-8 sequence starting at s, or 0 if there is none;
   never looks past the terminating NUL */
static int
utf8_seqlen(const unsigned char *s)
{
    int i, len;

    if (s[0] < 0x80)
        return 1;
    if (s[0] >= 0xC2 && s[0] <= 0xDF)
        len = 2;
    else if (s[0] >= 0xE0 && s[0] <= 0xEF)
        len = 3;
    else if (s[0] >= 0xF0 && s[0] <= 0xF4)
        len = 4;
    else
        return 0;
    for (i = 1; i < len; i++)
        if ((s[i] & 0xC0) != 0x80)
            return 0;
    if ((s[0] == 0xE0 && s[1] < 0xA0) || (s[0] == 0xED && s[1] > 0x9F)
        || (s[0] == 0xF0 && s[1] < 0x90) || (s[0] == 0xF4 && s[1] > 0x8F))
        return 0;
    return len;
}

/* append the UTF-8 encoding of a character below 0x10000 to buf (which
   needs room for 3 bytes); returns the number of bytes written */
static int
utf8_encode(unsigned ch, char *buf)
{
    if (ch < 0x80) {
        buf[0] = (char) ch;
        return 1;
    } else if (ch < 0x800) {
        buf[0] = (char) (0xC0 | (ch >> 6));
        buf[1] = (char) (0x80 | (ch & 0x3F));
        return 2;
    }
    buf[0] = (char) (0xE0 | (ch >> 12));
    buf[1] = (char) (0x80 | ((ch >> 6) & 0x3F));
    buf[2] = (char) (0x80 | (ch & 0x3F));
    return 3;
}

/* drop the last character of str if a length limit cut it in the middle */
void
and_trim_utf8(char *str)
{
    size_t len = strlen(str), start = len;

    while (start > 0 && ((unsigned char) str[start - 1] & 0xC0) == 0x80)
        start--;
    /* str[start - 1] begins the last character, unless it is ASCII */
    if (start > 0 && (unsigned char) str[start - 1] >= 0xC0
        && !utf8_seqlen((const unsigned char *) &str[start - 1]))
        str[start - 1] = '\0';
}

/* write n Java characters to buf as UTF-8, as many as fit in size bytes with
   the terminating NUL; what the game can't show becomes '?' */
static void
jchars_to_utf8(const jchar *chars, int n, char *buf, int size)
{
    char ch[3];
    int i, len, k = 0;

    for (i = 0; i < n; i++) {
        if (chars[i] >= 0xA0 && (chars[i] < 0xD800 || chars[i] > 0xDFFF)) {
            len = utf8_encode((unsigned) chars[i], ch);
        } else {
            ch[0] = (chars[i] < 0x80 && isprint((int) chars[i]))
                        ? (char) chars[i] : '?';
            len = 1;
        }
        if (k + len >= size)
            break;
        (void) memcpy(&buf[k], ch, (size_t) len);
        k += len;
    }
    buf[k] = '\0';
}

/* copy of str as valid UTF-8: bytes that aren't part of a UTF-8 sequence
   are taken as CP437 symbols; the caller frees the result */
static char *
to_utf8(const char *str)
{
    const unsigned char *s = (const unsigned char *) (str ? str : "");
    char *res = (char *) alloc((unsigned) (3 * strlen((const char *) s) + 1));
    char *p = res;
    int len;

    while (*s) {
        if ((len = utf8_seqlen(s)) > 0) {
            (void) memcpy(p, s, (size_t) len);
            s += len;
            p += len;
        } else {
            p += utf8_encode(cp437_unicode[*s++], p);
        }
    }
    *p = '\0';
    return res;
}

static jbyteArray
create_bytearray(const char *str)
{
    char *utf8 = to_utf8(str);
    int len = (int) strlen(utf8);
    jbyteArray a = (*jEnv)->NewByteArray(jEnv, len);

    if (a && len > 0)
        (*jEnv)->SetByteArrayRegion(jEnv, a, 0, len, (const jbyte *) utf8);
    free(utf8);
    return a;
}

/* Java string for str; unlike NewStringUTF() this accepts text that was
   truncated in the middle of a character */
static jstring
create_jstring(const char *str)
{
    char *utf8 = to_utf8(str);
    const unsigned char *s = (const unsigned char *) utf8;
    jchar *buf = (jchar *) alloc((unsigned) ((strlen(utf8) + 1)
                                             * sizeof (jchar)));
    jstring res;
    unsigned long ch;
    int i, len, n = 0;

    while (*s) {
        len = utf8_seqlen(s);
        ch = (len == 1) ? s[0] : (unsigned long) (s[0] & (0xFF >> (len + 1)));
        for (i = 1; i < len; i++)
            ch = (ch << 6) | (s[i] & 0x3F);
        s += len;
        if (ch >= 0x10000UL) {
            ch -= 0x10000UL;
            buf[n++] = (jchar) (0xD800 | (ch >> 10));
            buf[n++] = (jchar) (0xDC00 | (ch & 0x3FF));
        } else {
            buf[n++] = (jchar) ch;
        }
    }
    res = (*jEnv)->NewString(jEnv, buf, n);
    free(buf);
    free(utf8);
    return res;
}

static void
destroy_jobject(jobject obj)
{
    (*jEnv)->DeleteLocalRef(jEnv, obj);
}

#define JNICallV(func, ...) \
    (*jEnv)->CallVoidMethod(jEnv, jAppInstance, func, ## __VA_ARGS__)
#define JNICallI(func, ...) \
    (*jEnv)->CallIntMethod(jEnv, jAppInstance, func, ## __VA_ARGS__)
#define JNICallO(func, ...) \
    (*jEnv)->CallObjectMethod(jEnv, jAppInstance, func, ## __VA_ARGS__)

/* -------------------------------------------------------------------------
 * JNI entry points (called from Java)
 * ---------------------------------------------------------------------- */

/* Main game thread entry: called by NetHackIO.RunNetHack() */
JNIEXPORT void JNICALL
Java_com_tbd_forkfront_engine_NetHackIO_RunNetHack(JNIEnv *env, jobject thiz,
                                                   jstring path)
{
    char *params[10];
    const char *pChars;

    jEnv = env;
    jAppInstance = thiz;
    jApp = (*jEnv)->GetObjectClass(jEnv, jAppInstance);

    /* Cache all method IDs up front */
    jDebugLog       = (*jEnv)->GetMethodID(jEnv, jApp, "debugLog",        "([B)V");
    jReceiveKey     = (*jEnv)->GetMethodID(jEnv, jApp, "receiveKeyCmd",   "()I");
    jReceivePosKey  = (*jEnv)->GetMethodID(jEnv, jApp, "receivePosKeyCmd","(I[I)I");
    jCreateWindow   = (*jEnv)->GetMethodID(jEnv, jApp, "createWindow",    "(I)I");
    jClearWindow    = (*jEnv)->GetMethodID(jEnv, jApp, "clearWindow",     "(II)V");
    jDisplayWindow  = (*jEnv)->GetMethodID(jEnv, jApp, "displayWindow",   "(II)V");
    jDestroyWindow  = (*jEnv)->GetMethodID(jEnv, jApp, "destroyWindow",   "(I)V");
    jPutString      = (*jEnv)->GetMethodID(jEnv, jApp, "putString",       "(II[BII)V");
    jSetHealthColor = (*jEnv)->GetMethodID(jEnv, jApp, "setHealthColor",  "(I)V");
    jRedrawStatus   = (*jEnv)->GetMethodID(jEnv, jApp, "redrawStatus",    "()V");
    jRawPrint       = (*jEnv)->GetMethodID(jEnv, jApp, "rawPrint",        "(I[B)V");
    jSetCursorPos   = (*jEnv)->GetMethodID(jEnv, jApp, "setCursorPos",    "(III)V");
    jPrintTile      = (*jEnv)->GetMethodID(jEnv, jApp, "printTile",       "(IIIIIIII)V");
    jYNFunction     = (*jEnv)->GetMethodID(jEnv, jApp, "ynFunction",      "([B[BI)V");
    jGetLine        = (*jEnv)->GetMethodID(jEnv, jApp, "getLine",         "([BIII)Ljava/lang/String;");
    jStartMenu      = (*jEnv)->GetMethodID(jEnv, jApp, "startMenu",       "(I)V");
    jAddMenu        = (*jEnv)->GetMethodID(jEnv, jApp, "addMenu",         "(IIJIII[BII)V");
    jEndMenu        = (*jEnv)->GetMethodID(jEnv, jApp, "endMenu",         "(I[B)V");
    jSelectMenu     = (*jEnv)->GetMethodID(jEnv, jApp, "selectMenu",      "(III)[J");
    jCliparound     = (*jEnv)->GetMethodID(jEnv, jApp, "cliparound",      "(IIIIII)V");
    jDelayOutput    = (*jEnv)->GetMethodID(jEnv, jApp, "delayOutput",     "()V");
    jHighlightDPad  = (*jEnv)->GetMethodID(jEnv, jApp, "highlightDPad",   "()V");
    jShowLog        = (*jEnv)->GetMethodID(jEnv, jApp, "showLog",         "(I)V");
    jSetUsername    = (*jEnv)->GetMethodID(jEnv, jApp, "setUsername",     "([B)V");
    jSetNumPadOption= (*jEnv)->GetMethodID(jEnv, jApp, "setNumPadOption", "(I)V");
    jAskName        = (*jEnv)->GetMethodID(jEnv, jApp, "askName",         "(I[Ljava/lang/String;)Ljava/lang/String;");
    jLoadSound      = (*jEnv)->GetMethodID(jEnv, jApp, "loadSound",       "([B)V");
    jPlaySound      = (*jEnv)->GetMethodID(jEnv, jApp, "playSound",       "([BI)V");
    jGetDumplogDir  = (*jEnv)->GetMethodID(jEnv, jApp, "getDumplogDir",   "()Ljava/lang/String;");
    jStatusInit     = (*jEnv)->GetMethodID(jEnv, jApp, "statusInit",      "()V");
    jStatusEnableField = (*jEnv)->GetMethodID(jEnv, jApp, "statusEnableField",
                                              "(ILjava/lang/String;Ljava/lang/String;Z)V");
    jStatusUpdate   = (*jEnv)->GetMethodID(jEnv, jApp, "statusUpdate",
                                           "(ILjava/lang/String;JIII[J)V");
    jStatusFinish   = (*jEnv)->GetMethodID(jEnv, jApp, "statusFinish",    "()V");

    if (!(jReceiveKey && jReceivePosKey && jCreateWindow && jClearWindow
          && jDisplayWindow && jDestroyWindow && jPutString && jRawPrint
          && jSetCursorPos && jPrintTile && jYNFunction && jGetLine
          && jStartMenu && jAddMenu && jEndMenu && jSelectMenu
          && jCliparound && jDelayOutput && jHighlightDPad && jShowLog
          && jSetUsername && jSetNumPadOption && jAskName
          && jSetHealthColor && jRedrawStatus && jLoadSound && jPlaySound
          && jGetDumplogDir)) {
        debuglog("winandroid: failed to find required JNI methods");
        return;
    }

    pChars = (*jEnv)->GetStringUTFChars(jEnv, path, 0);
    if (chdir(pChars) != 0)
        debuglog("chdir to '%s' failed: %d", pChars, errno);
    (*jEnv)->ReleaseStringUTFChars(jEnv, path, pChars);

    params[0] = "nethack";
    params[1] = 0;

    NetHackMain(1, params);
}

/* Save current game state: requested by Java in
   Activity.onSaveInstanceState(), then called on the engine thread */
JNIEXPORT void JNICALL
Java_com_tbd_forkfront_engine_NetHackIO_SaveNetHackState(JNIEnv *env,
                                                         jobject thiz)
{
    if (!program_state.gameover && program_state.something_worth_saving) {
        write_save_meta(); /* where the game stands, for the character list */
        save_currentstate();
    }
}

/* The equipment page.  Same order as the Slot enum in Equipment.java. */
enum equip_slots {
    EQ_EYES, EQ_HEAD, EQ_NECK, EQ_CLOAK, EQ_BODY, EQ_SHIRT, EQ_WEAPON,
    EQ_HANDS, EQ_SHIELD, EQ_RIGHT_RING, EQ_FEET, EQ_LEFT_RING,
    EQ_SECOND_WEAPON, EQ_CHAINED, EQ_QUIVER, EQ_COUNT
};

/* extended command to run next instead of asking for one, or Null */
static int (*equip_command)(void) = 0;

static struct obj *
equip_worn(int slot)
{
    switch (slot) {
    case EQ_EYES: return ublindf;
    case EQ_HEAD: return uarmh;
    case EQ_NECK: return uamul;
    case EQ_CLOAK: return uarmc;
    case EQ_BODY: return uarm;
    case EQ_SHIRT: return uarmu;
    case EQ_WEAPON: return uwep;
    case EQ_HANDS: return uarmg;
    case EQ_SHIELD: return uarms;
    case EQ_RIGHT_RING: return uright;
    case EQ_FEET: return uarmf;
    case EQ_LEFT_RING: return uleft;
    case EQ_SECOND_WEAPON: return uswapwep;
    case EQ_CHAINED: return uball;
    case EQ_QUIVER: return uquiver;
    }
    return (struct obj *) 0;
}

/* Can o, from the inventory, be proposed for this slot?  Only tells the
   kinds of objects apart: the command decides if it is possible. */
static boolean
equip_fits(int slot, struct obj *o)
{
    if ((o->owornmask & (W_ARMOR | W_ACCESSORY | W_BALL | W_CHAIN))
        || o->invlet == NOINVSYM || o == equip_worn(slot))
        return FALSE;

    switch (slot) {
    case EQ_EYES:
        return o->otyp == BLINDFOLD || o->otyp == TOWEL
               || o->otyp == LENSES;
    case EQ_HEAD: return is_helmet(o);
    case EQ_NECK: return o->oclass == AMULET_CLASS;
    case EQ_CLOAK: return is_cloak(o);
    case EQ_BODY: return is_suit(o);
    case EQ_SHIRT: return is_shirt(o);
    case EQ_HANDS: return is_gloves(o);
    case EQ_SHIELD: return is_shield(o);
    case EQ_FEET: return is_boots(o);
    case EQ_RIGHT_RING:
    case EQ_LEFT_RING:
        return o->oclass == RING_CLASS || o->otyp == MEAT_RING;
    case EQ_WEAPON:
        return o->oclass == WEAPON_CLASS || is_weptool(o);
    case EQ_QUIVER:
        if (o == uwep)
            return FALSE;
        return (o->oclass == WEAPON_CLASS && !is_launcher(o))
               || (uwep && ammo_and_launcher(o, uwep))
               || (uswapwep && ammo_and_launcher(o, uswapwep));
    }
    return FALSE;
}

/* "tile <tab> letter <tab> name" */
static void
equip_set_item(jobjectArray array, int idx, struct obj *o)
{
    char buf[BUFSZ * 2];
    glyph_info gi;
    long mask = o->owornmask;
    jstring jstr;

    map_glyphinfo(0, 0, obj_to_glyph(o, rn2_on_display_rng), 0U, &gi);
    /* the slot already tells "(being worn)"; what doname() adds for
       weapons says more, such as "(weapon in hands)" */
    o->owornmask &= W_WEAPONS;
    Snprintf(buf, sizeof buf, "%d\t%c\t%s", gi.gm.tileidx,
             carried(o) ? o->invlet : ' ', doname(o));
    o->owornmask = mask;
    jstr = create_jstring(buf);
    (*jEnv)->SetObjectArrayElement(jEnv, array, idx, jstr);
    destroy_jobject(jstr);
}

/* For each slot, what is there (or null) then what could be put there.
   Called on the engine thread while it waits for input. */
JNIEXPORT jobjectArray JNICALL
Java_com_tbd_forkfront_engine_NetHackIO_GetEquipment(JNIEnv *env,
                                                     jobject thiz UNUSED)
{
    jclass string_class, array_class;
    jobjectArray res, items;
    struct obj *o;
    int slot, n;

    if (program_state.gameover || !program_state.something_worth_saving)
        return (jobjectArray) 0;

    string_class = (*env)->FindClass(env, "java/lang/String");
    array_class = (*env)->FindClass(env, "[Ljava/lang/String;");
    res = (*env)->NewObjectArray(env, EQ_COUNT, array_class, 0);
    for (slot = 0; slot < EQ_COUNT; slot++) {
        n = 1;
        for (o = gi.invent; o; o = o->nobj)
            if (equip_fits(slot, o))
                n++;
        items = (*env)->NewObjectArray(env, n, string_class, 0);
        if ((o = equip_worn(slot)) != 0)
            equip_set_item(items, 0, o);
        n = 1;
        for (o = gi.invent; o; o = o->nobj)
            if (equip_fits(slot, o))
                equip_set_item(items, n++, o);
        (*env)->SetObjectArrayElement(env, res, slot, items);
        destroy_jobject(items);
    }
    destroy_jobject(array_class);
    destroy_jobject(string_class);
    return res;
}

/* The menu the player is choosing in, or WIN_ERR */
static winid menu_shown = WIN_ERR;

/* The command that uses an object of the inventory, for a shortcut, or 0 */
static char
use_key(struct obj *o)
{
    switch (o->oclass) {
    case POTION_CLASS:
        return 'q';
    case SCROLL_CLASS:
    case SPBOOK_CLASS:
        return 'r';
    case WAND_CLASS:
        return 'z';
    case FOOD_CLASS:
        return 'e';
    case TOOL_CLASS:
        return 'a';
    case RING_CLASS:
    case AMULET_CLASS:
        return (o->owornmask & (W_RING | W_AMUL)) ? 'R' : 'P';
    case WEAPON_CLASS:
        return 'w';
    case ARMOR_CLASS:
        return (o->owornmask & W_ARMOR) ? 'T' : 'W';
    }
    return 0;
}

/* The sheet of the object with this letter, while the inventory is shown:
   the key of a shortcut (empty if none) and a short name, then its full
   name, its kind, its weight, then what is not known yet.  Called on the
   engine thread while it waits for the choice. */
JNIEXPORT jobjectArray JNICALL
Java_com_tbd_forkfront_engine_NetHackIO_GetObjectInfo(JNIEnv *env,
                                                      jobject thiz UNUSED,
                                                      jint letter)
{
    const char *lines[7];
    char weight[BUFSZ], key[2];
    jclass string_class;
    jobjectArray res;
    struct obj *o;
    int i, n = 0;

    if (program_state.gameover || !program_state.something_worth_saving
        || menu_shown == WIN_ERR
        || (menu_shown != WIN_INVEN
            && menu_shown != gc.cached_pickinv_win))
        return (jobjectArray) 0;
    for (o = gi.invent; o; o = o->nobj)
        if (o->invlet == letter)
            break;
    if (!o)
        return (jobjectArray) 0;

    key[0] = use_key(o), key[1] = '\0';
    lines[n++] = key;
    lines[n++] = cxname(o);
    lines[n++] = doname(o);
    lines[n++] = let_to_name(o->oclass, FALSE, FALSE);
    Sprintf(weight, _("Weight: %u"), o->owt);
    lines[n++] = weight;
    if (!objects[o->otyp].oc_name_known && !objects[o->otyp].oc_uname)
        lines[n++] = _("Not identified yet.");
    if (!o->bknown)
        lines[n++] = _("Blessed or cursed: unknown.");

    string_class = (*env)->FindClass(env, "java/lang/String");
    res = (*env)->NewObjectArray(env, n, string_class, 0);
    for (i = 0; i < n; i++) {
        jstring js = create_jstring(lines[i]);

        (*env)->SetObjectArrayElement(env, res, i, js);
        destroy_jobject(js);
    }
    destroy_jobject(string_class);
    return res;
}

/* The lines as a Java array of strings */
static jobjectArray
lines_to_array(JNIEnv *env, const char **lines, int n)
{
    jclass string_class = (*env)->FindClass(env, "java/lang/String");
    jobjectArray res = (*env)->NewObjectArray(env, n, string_class, 0);
    int i;

    for (i = 0; i < n; i++) {
        jstring js = create_jstring(lines[i]);

        (*env)->SetObjectArrayElement(env, res, i, js);
        destroy_jobject(js);
    }
    destroy_jobject(string_class);
    return res;
}

#define QUERY_SQUARE_NAME 1

/* The short name of a monster or object seen on this square, or nothing */
static jobjectArray
query_square_name(JNIEnv *env, int x, int y)
{
    const char *lines[1], *firstmatch = 0;
    char buf[BUFSZ];
    coord cc;
    int glyph;

    if (!isok(x, y) || u_at(x, y))
        return (jobjectArray) 0;
    glyph = glyph_at(x, y);
    if (!glyph_is_monster(glyph) && !glyph_is_object(glyph)
        && !glyph_is_invisible(glyph))
        return (jobjectArray) 0;
    cc.x = x, cc.y = y;
    buf[0] = '\0';
    (void) do_screen_description(cc, TRUE, 0, buf, &firstmatch, NULL);
    if (!firstmatch || !*firstmatch)
        return (jobjectArray) 0;
    lines[0] = firstmatch;
    return lines_to_array(env, lines, 1);
}

#define QUERY_LEVEL_FEATURES 2
#define MAX_FEATURES 60

/* Is this remembered map symbol a place worth going back to? */
static boolean
feature_cmap(int cmap)
{
    switch (cmap) {
    case S_upstair: case S_dnstair: case S_upladder: case S_dnladder:
    case S_brupstair: case S_brdnstair: case S_brupladder:
    case S_brdnladder: case S_altar: case S_grave: case S_throne:
    case S_sink: case S_fountain: case S_magic_portal:
        return TRUE;
    }
    return FALSE;
}

/* The places of the level the hero remembers: stairs, ladders, altars,
   fountains...  One line each, the stairs and ladders first: x, y, the
   distance from the hero and the name, separated by tabs. */
static jobjectArray
query_level_features(JNIEnv *env)
{
    static char buf[MAX_FEATURES][BUFSZ];
    const char *lines[MAX_FEATURES];
    int pass, x, y, n = 0;

    for (pass = 0; pass < 2; pass++)
        for (y = 0; y < ROWNO; y++)
            for (x = 1; x < COLNO; x++) {
                int glyph = levl[x][y].glyph, cmap;

                if (n >= MAX_FEATURES || !glyph_is_cmap(glyph))
                    continue;
                cmap = glyph_to_cmap(glyph);
                if (!feature_cmap(cmap)
                    || (pass == 0) != (cmap <= S_brdnladder))
                    continue;
                Snprintf(buf[n], BUFSZ, "%d\t%d\t%d\t%s", x, y,
                         distmin(u.ux, u.uy, x, y),
                         C_("symbol", defsyms[cmap].explanation));
                lines[n] = buf[n];
                n++;
            }
    return lines_to_array(env, lines, n);
}

#define QUERY_GAME_STATS 3
#define MAX_KILL_LINES 15

/* For the most killed creatures first */
static int
cmp_killed(const genericptr vptr1, const genericptr vptr2)
{
    int i1 = *(const int *) vptr1, i2 = *(const int *) vptr2;
    int d1 = svm.mvitals[i1].died, d2 = svm.mvitals[i2].died;

    return (d1 != d2) ? d2 - d1 : i1 - i2;
}

/* Where the game stands: turns, depth, experience, gold, then the
   creatures killed, the most killed first */
static jobjectArray
query_game_stats(JNIEnv *env)
{
    static char buf[6 + MAX_KILL_LINES][BUFSZ];
    const char *lines[6 + MAX_KILL_LINES];
    int kinds[NUMMONS];
    int i, n = 0, nkinds = 0;
    long total = 0L;

    for (i = LOW_PM; i < NUMMONS; i++)
        if (svm.mvitals[i].died) {
            kinds[nkinds++] = i;
            total += (long) svm.mvitals[i].died;
        }
    qsort((genericptr_t) kinds, nkinds, sizeof *kinds, cmp_killed);

    Sprintf(buf[n], _("Turns: %ld"), svm.moves);
    n++;
    Sprintf(buf[n], _("Deepest level reached: %d"),
            deepest_lev_reached(FALSE));
    n++;
    Sprintf(buf[n], _("Experience level: %d"), u.ulevel);
    n++;
    Sprintf(buf[n], _("Gold carried: %ld"), money_cnt(gi.invent));
    n++;
    Sprintf(buf[n], _("Creatures vanquished: %ld"), total);
    n++;
    for (i = 0; i < nkinds && i < MAX_KILL_LINES; i++) {
        Snprintf(buf[n], BUFSZ, "%d \u00d7 %s",
                 (int) svm.mvitals[kinds[i]].died,
                 C_("monster", pmname(&mons[kinds[i]], NEUTRAL)));
        n++;
    }
    for (i = 0; i < n; i++)
        lines[i] = buf[i];
    return lines_to_array(env, lines, n);
}

/* Information asked by the interface while the game waits for a command.
   Called on the engine thread; returns null when there is nothing. */
JNIEXPORT jobjectArray JNICALL
Java_com_tbd_forkfront_engine_NetHackIO_Query(JNIEnv *env,
                                              jobject thiz UNUSED,
                                              jint kind, jint a, jint b)
{
    if (program_state.gameover || !program_state.something_worth_saving
        || program_state.input_state != commandInp)
        return (jobjectArray) 0;
    switch (kind) {
    case QUERY_SQUARE_NAME:
        return query_square_name(env, a, b);
    case QUERY_LEVEL_FEATURES:
        return query_level_features(env);
    case QUERY_GAME_STATS:
        return query_game_stats(env);
    }
    return (jobjectArray) 0;
}

/* Prepares the command that puts the object with this letter in the slot,
   or that empties it for '-'.  Returns the key that runs the command, or 0
   if the game is not waiting for one. */
JNIEXPORT jint JNICALL
Java_com_tbd_forkfront_engine_NetHackIO_PrepareEquip(JNIEnv *env UNUSED,
                                                     jobject thiz UNUSED,
                                                     jint slot, jint letter)
{
    struct obj *o = 0, *worn = equip_worn(slot);

    if (program_state.gameover || !program_state.something_worth_saving
        || program_state.input_state != commandInp || cmdq_peek(CQ_CANNED))
        return 0;

    if (letter != HANDS_SYM) {
        for (o = gi.invent; o; o = o->nobj)
            if (o->invlet == letter && equip_fits(slot, o))
                break;
        if (!o)
            return 0;
    }

    /* The queued keys answer the questions of the command.  One that is not
       asked would be run as a command: don't queue it if the command gives
       up before. */
    switch (slot) {
    case EQ_SECOND_WEAPON:
        equip_command = doswapweapon;
        break;
    case EQ_WEAPON:
        equip_command = dowield;
        cmdq_add_key(CQ_CANNED, (char) letter);
        break;
    case EQ_QUIVER:
        if (!gi.invent)
            return 0;
        equip_command = dowieldquiver;
        cmdq_add_key(CQ_CANNED, (char) letter);
        break;
    case EQ_CHAINED:
        return 0;
    default:
        if (letter == HANDS_SYM) {
            if (!worn)
                return 0;
            equip_command = ia_dotakeoff;
            cmdq_add_key(CQ_CANNED, worn->invlet);
        } else if (worn) {
            return 0;
        } else if (o->oclass == ARMOR_CLASS) {
            equip_command = dowear;
            if (!verysmall(gy.youmonst.data) && !nohands(gy.youmonst.data))
                cmdq_add_key(CQ_CANNED, (char) letter);
        } else {
            equip_command = doputon;
            cmdq_add_key(CQ_CANNED, (char) letter);
            if ((slot == EQ_RIGHT_RING || slot == EQ_LEFT_RING)
                && !uleft && !uright && !nolimbs(gy.youmonst.data))
                cmdq_add_key(CQ_CANNED, (slot == EQ_LEFT_RING) ? 'l' : 'r');
        }
        break;
    }
    return extcmd_initiator();
}

/* -------------------------------------------------------------------------
 * Lifecycle helpers used by Java
 * ---------------------------------------------------------------------- */

/* A small dialog with the text and one button, closed by the player */
static void
and_tell(const char *text)
{
    jbyteArray jq = create_bytearray(text);
    jbyteArray jb = (*jEnv)->NewByteArray(jEnv, 1);
    jbyte ok = '\n'; /* labelled OK by NH_Question.java */

    (*jEnv)->SetByteArrayRegion(jEnv, jb, 0, 1, &ok);
    JNICallV(jYNFunction, jq, jb, '\n');
    destroy_jobject(jq);
    destroy_jobject(jb);
    (void) and_nhgetch();
}

/* The hero as on the status line, then where and how the game stands:
   "Sam the Stripling" and "Dlvl:2 HP:16(16) Xp:1 $:0 T:1".  Also written
   in the .meta file of the save by androidmain.c. */
void
and_game_summary(char *who, char *stats)
{
    char num[40];

    Strcpy(who, svp.plname);
    who[0] = highc(who[0]);
    Strcat(who, title_the());
    Strcat(who, !Upolyd
                    ? gendered_word(rank_of(u.ulevel, Role_switch,
                                            flags.female), flags.female)
                    : pmname(&mons[u.umonnum], Ugender));
    (void) describe_level(stats, 0);
    (void) mungspaces(stats);
    Sprintf(num, "%d(%d)", Upolyd ? u.mh : u.uhp,
            Upolyd ? u.mhmax : u.uhpmax);
    Sprintf(eos(stats), _(" HP:%s"), num);
    Sprintf(num, "%d", u.ulevel);
    Sprintf(eos(stats), _(" Xp:%s"), num);
    Sprintf(eos(stats), " $:%ld", money_cnt(gi.invent));
    Sprintf(num, "%ld", svm.moves);
    Sprintf(eos(stats), _(" T:%s"), num);
}

/* "Save and quit" of the side menu, already confirmed there. Like dosave(),
   but without questions. Only call it where a command is expected. */
static void
save_and_exit(void)
{
    char buf[BUFSZ * 2], who[BUFSZ], stats[BUFSZ];

    /* before saving, which frees the game */
    and_game_summary(who, stats);
    write_save_meta();
    clear_nhwindow(WIN_MESSAGE);
    pline("Saving...");
    program_state.done_hup = 0;
    /* a debug-mode game may have kept its save file: replace it */
    if (gs.SAVEF[0])
        (void) delete_savefile();
    if (dosave0()) {
        program_state.savefile_completed++;
        u.uhp = -1; /* universal game's over indicator */
        /* the message window of the UI never waits: a small dialog
           says the game is saved until the player closes it */
        Snprintf(buf, sizeof buf, "%s\n%s\n\n%s %s", who, stats,
                 _("Your game is saved."), _("Be seeing you..."));
        and_tell(buf);
        exit_nhwindows(_("Be seeing you..."));
        nh_terminate(EXIT_SUCCESS);
    }
    docrt();
}

void
set_username(void)
{
    jbyteArray username = create_bytearray(svp.plname);
    JNICallV(jSetUsername, username);
    destroy_jobject(username);
}

/* -------------------------------------------------------------------------
 * Debug logging
 * ---------------------------------------------------------------------- */

void
debuglog(const char *fmt, ...)
{
    char buf[256];

    if (fmt) {
        va_list args;
        va_start(args, fmt);
        vsnprintf(buf, sizeof buf, fmt, args);
        va_end(args);
    } else {
        strcpy(buf, "(null)");
    }

    __android_log_print(ANDROID_LOG_INFO, "NetHackNative", "%s", buf);

    if (jEnv && jAppInstance && jDebugLog) {
        jbyteArray jstr = create_bytearray(buf);
        JNICallV(jDebugLog, jstr);
        destroy_jobject(jstr);
    }
}

void
and_error(const char *fmt, ...)
{
    char buf[256];
    va_list args;

    va_start(args, fmt);
    vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);

    debuglog("ERROR: %s", buf);
    nh_terminate(EXIT_FAILURE);
}

/* -------------------------------------------------------------------------
 * Window system init / teardown
 * ---------------------------------------------------------------------- */

static void
and_init_nhwindows(int *argcp UNUSED, char **argv UNUSED)
{
    iflags.window_inited = TRUE;
}

static void
and_exit_nhwindows(const char *str UNUSED)
{
    iflags.window_inited = FALSE;
}

static void
and_suspend_nhwindows(const char *str UNUSED)
{
}

static void
and_resume_nhwindows(void)
{
}

static void
and_get_nh_event(void)
{
}

/* -------------------------------------------------------------------------
 * Window lifecycle
 * ---------------------------------------------------------------------- */

/* The text that ends the game ("Goodbye...", how the hero ended, the
   score) and the list of the best scores that follows get pages of their
   own in the interface: same values in NhEngineCallbacks.java */
#define NHW_GAMEOVER_TEXT 0x105
#define NHW_SCORES_TEXT 0x106

static winid
and_create_nhwindow(int type)
{
    static boolean gameover_text_done = FALSE, scores_text_done = FALSE;

    /* really_done() destroys the map, then creates that window first,
       and topten() the one of the scores */
    if (type == NHW_TEXT && program_state.gameover && WIN_MAP == WIN_ERR) {
        if (!gameover_text_done) {
            gameover_text_done = TRUE;
            type = NHW_GAMEOVER_TEXT;
        } else if (!scores_text_done && iflags.toptenwin) {
            scores_text_done = TRUE;
            type = NHW_SCORES_TEXT;
        }
    }
    return JNICallI(jCreateWindow, type);
}

static void
and_clear_nhwindow(winid wid)
{
    JNICallV(jClearWindow, wid, Is_rogue_level(&u.uz));
}

static void
and_display_nhwindow(winid wid, boolean blocking)
{
    if (wid != WIN_MESSAGE && wid != WIN_MAP)
        blocking = TRUE;
    JNICallV(jDisplayWindow, wid, blocking);
    if (blocking)
        and_nhgetch();
}

static void
and_destroy_nhwindow(winid wid)
{
    JNICallV(jDestroyWindow, wid);
}

static void
and_curs(winid wid, int x, int y)
{
    JNICallV(jSetCursorPos, wid, x, y);
}

/* -------------------------------------------------------------------------
 * Text output
 * ---------------------------------------------------------------------- */

/* Track current text attributes so putstr(ATR_NONE) inherits them */
static int text_attribs = 0;
static int text_color   = CLR_WHITE;

void
term_start_attr(int attr)
{
    text_attribs |= 1 << attr;
}

void
term_end_attr(int attr)
{
    text_attribs &= ~(1 << attr);
}

void
term_start_color(int color)
{
    text_color = color;
}

void
term_end_color(void)
{
    text_color = CLR_WHITE;
}

/* Core putstr with explicit color — used internally for status rendering */
void
and_putstr_ex(winid wid, int attr, const char *str, int append, int nhcolor)
{
    if (!str || !*str)
        return;
    jbyteArray jstr = create_bytearray(str);
    JNICallV(jPutString, wid, attr, jstr, append, nhcolor);
    destroy_jobject(jstr);
}

static void
and_putstr(winid wid, int attr, const char *str)
{
    if (attr)
        attr = 1 << attr;
    else
        attr = text_attribs;

    and_putstr_ex(wid, attr, str, 0, text_color);

    if (wid == WIN_MESSAGE) {
        save_msg(str);
        if (!restoring_msghistory)
            theme_sound_for_message(str);
#ifdef USER_SOUNDS
        if (!restoring_msghistory)
            play_sound_for_message(str);
#endif
    }
}

/* Sounds of the theme, in the assets of the app; ForkFront plays them
   when they are turned on in its settings */
static void
theme_sound(const char *name)
{
    char buf[40];
    jbyteArray jstr;

    Snprintf(buf, sizeof buf, "theme:%s", name);
    jstr = create_bytearray(buf);
    JNICallV(jPlaySound, jstr, 100);
    destroy_jobject(jstr);
}

/* Whether msg is fmt, translated, with any text in place of its one
   conversion (%s or %d) */
static boolean
message_is(const char *msg, const char *fmt)
{
    const char *tr = _(fmt), *conv = strchr(tr, '%');
    size_t mlen = strlen(msg), plen, slen;

    if (!conv)
        return !strcmp(msg, tr);
    plen = (size_t) (conv - tr);
    slen = strlen(conv + 2);
    return mlen > plen + slen && !strncmp(msg, tr, plen)
           && !strcmp(msg + mlen - slen, conv + 2);
}

static void
theme_sound_for_message(const char *msg)
{
    if (message_is(msg, "The door opens.")
        || message_is(msg, "The door closes."))
        theme_sound("door");
    else if (message_is(msg, "You kill %s!")
             || message_is(msg, "You destroy %s!"))
        theme_sound("kill");
    else if (message_is(msg, "Welcome to experience level %d."))
        theme_sound("levelup");
}

static void
and_putmixed(winid wid, int attr, const char *str)
{
    genl_putmixed(wid, attr, str);
}

static void
and_display_file(const char *name, boolean complain UNUSED)
{
    dlb *f;
    char buf[BUFSZ];
    char *cr;

    and_clear_nhwindow(WIN_MESSAGE);
    f = dlb_fopen(name, "r");
    if (f) {
        winid datawin = and_create_nhwindow(NHW_TEXT);
        boolean empty = TRUE;

        while (dlb_fgets(buf, BUFSZ, f)) {
            if ((cr = strchr(buf, '\n')) != 0)
                *cr = '\0';
            if (strchr(buf, '\t') != 0)
                (void) tabexpand(buf);
            empty = FALSE;
            and_putstr(datawin, 0, buf);
        }
        (void) dlb_fclose(f);
        if (!empty)
            and_display_nhwindow(datawin, TRUE);
        and_destroy_nhwindow(datawin);
    }
}

/* -------------------------------------------------------------------------
 * Map rendering
 * ---------------------------------------------------------------------- */

static void
and_print_glyph(winid wid, coordxy x, coordxy y,
                const glyph_info *fg, const glyph_info *bg)
{
    /* Unexplored cells arrive with glyph == GLYPH_UNEXPLORED (full-screen
       redraw at display.c:1805 sends every cell, including unexplored
       ones). The Java side treats tile == -1 as "draw nothing" so the
       cell falls through to the background and the minimap shows it as
       unexplored. Without this check the unexplored sprite tiles across
       the entire map, making the dungeon look completely filled in. */
    int tile    = glyph_is_unexplored(fg->glyph) ? -1 : fg->gm.tileidx;
    int bktile  = (bg && !glyph_is_unexplored(bg->glyph) && bg->gm.tileidx >= 0)
                      ? bg->gm.tileidx : -1;
    int ch      = (fg->ttychar >= 0 && fg->ttychar < 256)
                      ? (int) cp437_unicode[fg->ttychar] : fg->ttychar;
    int col     = fg->gm.sym.color;
    unsigned int special = fg->gm.glyphflags;

    JNICallV(jPrintTile, wid, (int) x, (int) y, tile, bktile, ch, col,
             (int) special);
}

/* -------------------------------------------------------------------------
 * Raw output (used before window system is fully up)
 * ---------------------------------------------------------------------- */

static void
and_raw_print(const char *str)
{
    jbyteArray jstr = create_bytearray(str);
    JNICallV(jRawPrint, ATR_NONE, jstr);
    destroy_jobject(jstr);
}

static void
and_raw_print_bold(const char *str)
{
    jbyteArray jstr = create_bytearray(str);
    JNICallV(jRawPrint, ATR_BOLD, jstr);
    destroy_jobject(jstr);
}

static void
and_outrip(winid tmpwin UNUSED, int how UNUSED, time_t when UNUSED)
{
    /* RIP screen: ForkFront handles this via the game-over flow */
}

/* -------------------------------------------------------------------------
 * Menus
 * ---------------------------------------------------------------------- */

static void
and_start_menu(winid wid, unsigned long mbehavior UNUSED)
{
    JNICallV(jStartMenu, wid);
}

static void
and_add_menu(winid wid, const glyph_info *gi, const ANY_P *ident,
             char accelerator, char groupacc, int attr, int clr UNUSED,
             const char *str, unsigned int itemflags)
{
    int tile = (gi && gi->glyph != NO_GLYPH && gi->gm.tileidx >= 0)
                   ? gi->gm.tileidx : -1;
    boolean preselected = (itemflags & MENU_ITEMFLAGS_SELECTED) != 0;

    if (attr)
        attr = 1 << attr;

    jbyteArray jstr = create_bytearray(str);
    JNICallV(jAddMenu, wid, tile,
             (jlong)(ident ? ident->a_void : 0),
             (int) accelerator, (int) groupacc,
             attr, jstr, (int) preselected, -1 /* clr handled by core */);
    destroy_jobject(jstr);
}

static void
and_end_menu(winid wid, const char *prompt)
{
    jbyteArray jstr = create_bytearray(prompt ? prompt : "");
    JNICallV(jEndMenu, wid, jstr);
    destroy_jobject(jstr);
}

static int
and_select_menu_r(winid wid, int how, MENU_ITEM_P **selected, int reentry)
{
    jlongArray a;
    jlong *p, *q;
    int i, n;

    a = (jlongArray) JNICallO(jSelectMenu, wid, how, reentry);
    *selected = 0;

    if (a == 0)
        return -1;

    n = (*jEnv)->GetArrayLength(jEnv, a);

    if (n > 1) {
        n >>= 1; /* each selection is (id, count) pair */
        q = p = (*jEnv)->GetLongArrayElements(jEnv, a, 0);
        *selected = (MENU_ITEM_P *) malloc(sizeof(menu_item) * (size_t) n);
        for (i = 0; i < n; i++) {
            (*selected)[i].item.a_void = (genericptr_t) *p++;
            (*selected)[i].count       = (long) *p++;
            (*selected)[i].itemflags   = MENU_ITEMFLAGS_NONE;
        }
        (*jEnv)->ReleaseLongArrayElements(jEnv, a, q, 0);
    } else if (n == 1) {
        /* special signal: app wants to save-and-exit */
        if (!program_state.gameover && program_state.something_worth_saving) {
            n = 0;
        } else {
            n = and_select_menu_r(wid, how, selected, 1);
        }
    }

    destroy_jobject(a);
    return n;
}

static int
and_select_menu(winid wid, int how, MENU_ITEM_P **selected)
{
    int n;

    menu_shown = wid;
    n = and_select_menu_r(wid, how, selected, 0);
    menu_shown = WIN_ERR;
    return n;
}

static char
and_message_menu(char let UNUSED, int how UNUSED, const char *mesg)
{
    pline("%s", mesg);
    return 0;
}

/* -------------------------------------------------------------------------
 * Player character selection
 * ---------------------------------------------------------------------- */

/* role name for the menu: both forms until the gender is known */
static const char *
role_menu_name(int role, int gend)
{
    static char buf[QBUFSZ];

    if (!roles[role].name.f)
        return gendered_word(roles[role].name.m, gend);
    if (gend == 1)
        return _(roles[role].name.f);
    if (gend == 0)
        return _(roles[role].name.m);
    Snprintf(buf, sizeof buf, "%s/%s", _(roles[role].name.m),
             _(roles[role].name.f));
    return buf;
}

static void
and_player_selection(void)
{
    int i, result;
    char thisch, lastch = 0;
    int state = 0;
    winid win;
    anything any;
    menu_item *selected = 0;

    rigid_role_checks();

    while (flags.initalign < 0) {
        if (state < 2) {
            if (!state)
                flags.initrole = -1;
            flags.initrace = -1;
            state = 0;
        } else {
            state &= 1;
        }
        flags.initgend  = -1;
        flags.initalign = -1;

        /* Role selection */
        result = 1;
        if (flags.initrole < 0) {
            win = create_nhwindow(NHW_MENU);
            start_menu(win, MENU_BEHAVE_STANDARD);
            any = cg.zeroany;
            any.a_int = randrole(TRUE) + 1;
            add_menu(win, &nul_glyphinfo, &any, '*', 0,
                     ATR_NONE, NO_COLOR, _("Random"),
                     MENU_ITEMFLAGS_NONE);
            lastch = 0;
            for (i = 0; roles[i].name.m; i++) {
                if (ok_role(i, flags.initrace, flags.initgend,
                            flags.initalign)) {
                    any.a_int = i + 1;
                    thisch = lowc(roles[i].name.m[0]);
                    if (thisch == lastch)
                        thisch = highc(thisch);
                    add_menu(win, &nul_glyphinfo, &any, thisch, 0,
                             ATR_NONE, NO_COLOR,
                             role_menu_name(i, flags.initgend),
                             MENU_ITEMFLAGS_NONE);
                    lastch = thisch;
                }
            }
            end_menu(win, _("Pick a role or profession"));
            result = select_menu(win, PICK_ONE, &selected);
            destroy_nhwindow(win);
            if (result > 0)
                flags.initrole = selected[0].item.a_int - 1;
            if (selected)
                free((genericptr_t) selected), selected = 0;
        }

        if (result <= 0) {
            clearlocks();
            and_exit_nhwindows("bye");
            nh_terminate(EXIT_SUCCESS);
        }

        /* Race selection */
        if (flags.initrace < 0)
            flags.initrace = pick_race(flags.initrole, flags.initgend,
                                       flags.initalign, PICK_RIGID);
        result = 1;
        if (flags.initrace < 0) {
            win = create_nhwindow(NHW_MENU);
            start_menu(win, MENU_BEHAVE_STANDARD);
            any = cg.zeroany;
            any.a_int = randrace(flags.initrole) + 1;
            add_menu(win, &nul_glyphinfo, &any, '*', 0,
                     ATR_NONE, NO_COLOR, _("Random"),
                     MENU_ITEMFLAGS_NONE);
            for (i = 0; races[i].noun; i++) {
                if (ok_race(flags.initrole, i, flags.initgend,
                            flags.initalign)) {
                    any.a_int = i + 1;
                    add_menu(win, &nul_glyphinfo, &any, races[i].noun[0], 0,
                             ATR_NONE, NO_COLOR,
                             gendered_word(races[i].noun, flags.initgend),
                             MENU_ITEMFLAGS_NONE);
                }
            }
            end_menu(win, _("Pick a race or species"));
            result = select_menu(win, PICK_ONE, &selected);
            destroy_nhwindow(win);
            if (result > 0) {
                flags.initrace = selected[0].item.a_int - 1;
                state |= 1;
            }
            if (selected)
                free((genericptr_t) selected), selected = 0;
        }
        if (result <= 0)
            continue;

        /* Gender selection */
        flags.initgend = pick_gend(flags.initrole, flags.initrace,
                                   flags.initalign, PICK_RIGID);
        result = 1;
        if (flags.initgend < 0) {
            win = create_nhwindow(NHW_MENU);
            start_menu(win, MENU_BEHAVE_STANDARD);
            any = cg.zeroany;
            any.a_int = randgend(flags.initrole, flags.initrace) + 1;
            add_menu(win, &nul_glyphinfo, &any, '*', 0,
                     ATR_NONE, NO_COLOR, _("Random"),
                     MENU_ITEMFLAGS_NONE);
            for (i = 0; i < ROLE_GENDERS; i++) {
                if (ok_gend(flags.initrole, flags.initrace, i,
                            flags.initalign)) {
                    any.a_int = i + 1;
                    add_menu(win, &nul_glyphinfo, &any, genders[i].adj[0], 0,
                             ATR_NONE, NO_COLOR, _(genders[i].adj),
                             MENU_ITEMFLAGS_NONE);
                }
            }
            end_menu(win, _("Pick a gender or sex"));
            result = select_menu(win, PICK_ONE, &selected);
            destroy_nhwindow(win);
            if (result > 0) {
                flags.initgend = selected[0].item.a_int - 1;
                state |= 2;
            }
            if (selected)
                free((genericptr_t) selected), selected = 0;
        }
        if (result <= 0)
            continue;

        /* Alignment selection */
        flags.initalign = pick_align(flags.initrole, flags.initrace,
                                     flags.initgend, PICK_RIGID);
        result = 1;
        if (flags.initalign < 0) {
            win = create_nhwindow(NHW_MENU);
            start_menu(win, MENU_BEHAVE_STANDARD);
            any = cg.zeroany;
            any.a_int = randalign(flags.initrole, flags.initrace) + 1;
            add_menu(win, &nul_glyphinfo, &any, '*', 0,
                     ATR_NONE, NO_COLOR, _("Random"),
                     MENU_ITEMFLAGS_NONE);
            for (i = 0; i < ROLE_ALIGNS; i++) {
                if (ok_align(flags.initrole, flags.initrace, flags.initgend,
                             i)) {
                    any.a_int = i + 1;
                    add_menu(win, &nul_glyphinfo, &any, aligns[i].adj[0], 0,
                             ATR_NONE, NO_COLOR,
                             gendered_word(aligns[i].adj, flags.initgend),
                             MENU_ITEMFLAGS_NONE);
                }
            }
            end_menu(win, _("Pick an alignment or creed"));
            result = select_menu(win, PICK_ONE, &selected);
            destroy_nhwindow(win);
            if (result > 0)
                flags.initalign = selected[0].item.a_int - 1;
            if (selected)
                free((genericptr_t) selected), selected = 0;
        }
    }
}

/* -------------------------------------------------------------------------
 * Input
 * ---------------------------------------------------------------------- */

/* The Back key of Android when nothing is open: cancels what is asked, and
   at a command asks whether to save and quit (0x80 does it at once: "Save
   and quit" of the side menu).  Same value in GameInputRouter.java. */
#define ASK_SAVE_AND_QUIT 0x81
/* Sent by a long press on the map, before the square to describe: same
   value in MapGestureController.java */
#define DESCRIBE_SQUARE 0x82
/* Sent by a long press on Search or Wait, before the count and the
   command: same value in CommandPaletteWidget.java */
#define COUNT_PREFIX 0x83
/* Sent by a shortcut button before a command and the letter of the
   object it uses: same value in WidgetLayout.java */
#define ITEM_SHORTCUT 0x84

/* put the count of the next command in the input buffer, as typed */
static void
and_push_count(int n)
{
    char buf[12];
    int i;

    if (program_state.input_state != commandInp || n <= 0)
        return;
    if (gc.Cmd.num_pad)
        and_input_buffer_push((char) gc.Cmd.spkeys[NHKF_COUNT]);
    Sprintf(buf, "%d", n);
    for (i = 0; buf[i]; i++)
        and_input_buffer_push(buf[i]);
}

static int
and_nhgetch(void)
{
    int c;

    if (!and_input_buffer_is_empty())
        return (int) and_input_buffer_pop();

    c = JNICallI(jReceiveKey);

    if (c == DESCRIBE_SQUARE)
        return and_nhgetch(); /* only meant for a command */
    if (c == ITEM_SHORTCUT) {
        (void) JNICallI(jReceiveKey), (void) JNICallI(jReceiveKey);
        return and_nhgetch(); /* likewise */
    }
    if (c == COUNT_PREFIX) {
        and_push_count(JNICallI(jReceiveKey));
        return and_nhgetch();
    }
    if (c == 0x80 || c == ASK_SAVE_AND_QUIT) {
        /* once saved, the extra ones must not skip the last messages */
        if (!program_state.gameover && program_state.something_worth_saving
            && !program_state.savefile_completed)
            return '\033';
        return and_nhgetch();
    }
    return c;
}

static boolean bMouseLock;

void
lock_mouse_cursor(boolean bLock)
{
    bMouseLock = bLock;
}

static int
and_nh_poskey(coordxy *x, coordxy *y, int *mod)
{
    int c;

    if (!and_input_buffer_is_empty())
        return (int) and_input_buffer_pop();

    jintArray a = (*jEnv)->NewIntArray(jEnv, 2);
    c = JNICallI(jReceivePosKey, bMouseLock, a);
    if (!c) {
        int *e = (*jEnv)->GetIntArrayElements(jEnv, a, 0);
        *x   = (coordxy) e[0];
        *y   = (coordxy) e[1];
        *mod = CLICK_1;
        (*jEnv)->ReleaseIntArrayElements(jEnv, a, e, 0);
    }
    destroy_jobject(a);
    if (c == COUNT_PREFIX) {
        and_push_count(JNICallI(jReceiveKey));
        return and_nh_poskey(x, y, mod);
    }
    if (c == ITEM_SHORTCUT) {
        int cmd = JNICallI(jReceiveKey), letter = JNICallI(jReceiveKey);

        if (program_state.input_state != commandInp || program_state.gameover)
            return and_nh_poskey(x, y, mod);
        /* getobj() takes the letter from the queue, without asking */
        cmdq_add_key(CQ_CANNED, (char) letter);
        return cmd;
    }
    if (c == DESCRIBE_SQUARE) {
        coordxy sx, sy;
        int smod;

        /* the square follows; nothing happens if it does not */
        if (!and_nh_poskey(&sx, &sy, &smod)
            && program_state.input_state == commandInp
            && !program_state.gameover && isok(sx, sy)) {
            coord cc;

            cc.x = sx, cc.y = sy;
            (void) do_look(2, &cc);
        }
        return and_nh_poskey(x, y, mod);
    }
    if (c == ASK_SAVE_AND_QUIT) {
        if (program_state.gameover || !program_state.something_worth_saving)
            return and_nh_poskey(x, y, mod);
        if (program_state.input_state != commandInp)
            return '\033';
        if (yn_function(N_("Quit the game? It will be saved."), ynchars, 'n',
                        FALSE) == 'y')
            save_and_exit();
        return and_nh_poskey(x, y, mod);
    }
    if (c == 0x80) {
        if (program_state.gameover || !program_state.something_worth_saving)
            return and_nh_poskey(x, y, mod);
        /* Java sends several of these: the first ones cancel what is being
           asked, until the game waits for a command */
        if (program_state.input_state == commandInp)
            save_and_exit();
        return '\033';
    }
    return c;
}

static void
and_nhbell(void)
{
}

static int
and_doprev_message(void)
{
    JNICallV(jShowLog, 1);
    and_nhgetch();
    return 0;
}

/* Show log window after death */
void
and_you_die(void)
{
    JNICallV(jShowLog, 1);
    and_nhgetch();
}

/* -------------------------------------------------------------------------
 * Prompt functions
 * ---------------------------------------------------------------------- */

static char
and_yn_function(const char *question, const char *choices, char def)
{
    char ch;
    char message[BUFSZ];
    char res_ch[2];
    boolean digit_ok, allow_num;
    int esc, nChoices = 0;

    if (choices) {
        char *p;
        nChoices = (int) strlen(choices);
        p = strchr(choices, '\033');
        if (p)
            esc = (int) (p - choices);
        else
            esc = -1;
    } else {
        esc = -1;
    }
    allow_num = choices && strchr(choices, '#');

    /* Questions with at most 4 answers: a dialog with a button each, as
       the keyboard must never be needed.  Some 5.0 prompts use "\033x" to
       hide extra choices in the text prompt (e.g. "ynq\033a"): the dialog
       shows them all.  Spaces only separate choices ("ynq m"), and '#'
       (type a count) can't be a button: the count is lost, the menus
       allow it. */
    if (choices) {
        const char *cp;
        int vis = 0;

        for (cp = choices; *cp; cp++)
            if (*cp != '\033' && *cp != ' ' && *cp != '#')
                vis++;

        if (vis > 0 && vis <= 4) {
            jbyteArray jq = create_bytearray(question);
            jbyteArray jb = (*jEnv)->NewByteArray(jEnv, vis);
            jbyte *pTmp = (*jEnv)->GetByteArrayElements(jEnv, jb, 0);
            int idx = 0;

            for (cp = choices; *cp; cp++)
                if (*cp != '\033' && *cp != ' ' && *cp != '#')
                    pTmp[idx++] = (jbyte) *cp;
            (*jEnv)->ReleaseByteArrayElements(jEnv, jb, pTmp, 0);
            JNICallV(jYNFunction, jq, jb, def);
            destroy_jobject(jq);
            destroy_jobject(jb);
            return and_nhgetch();
        }
    }

    if (choices) {
        char choicebuf[QBUFSZ];
        Strcpy(choicebuf, choices);
        if (esc >= 0)
            choicebuf[esc] = '\0';
        if (def)
            Snprintf(message, sizeof message, "%s [%s](%c) ", question,
                     choicebuf, def);
        else
            Snprintf(message, sizeof message, "%s [%s]", question,
                     choicebuf);
    } else {
        Snprintf(message, sizeof message, "%s ", question);
    }

    /* Directional prompts: delegate to poskey for touch input; the core
       has already translated the question */
    if (strstr(question, "what direction")
        || strstr(question, _("what direction"))) {
        and_clear_nhwindow(WIN_MESSAGE);
        and_putstr(WIN_MESSAGE, ATR_BOLD, message);
        if (iflags.force_invmenu) {
            JNICallV(jHighlightDPad);
            return (char) and_nhgetch();
        } else {
            coordxy mx = (coordxy) u.ux, my = (coordxy) u.uy;
            int mmod = 0;
            int mc = and_nh_poskey(&mx, &my, &mmod);
            if (!mc) {
                int dx = (int) mx - (int) u.ux;
                int dy = (int) my - (int) u.uy;
                if      (dx >  2 * abs(dy)) { dx =  1; dy = 0; }
                else if (dy >  2 * abs(dx)) { dx =  0; dy = 1; }
                else if (dx < -2 * abs(dy)) { dx = -1; dy = 0; }
                else if (dy < -2 * abs(dx)) { dx =  0; dy = -1; }
                else { dx = sgn(dx); dy = sgn(dy); }
                return (dx == 0 && dy == 0) ? '.' : (char) xytodir(dx, dy);
            }
            return (char) mc;
        }
    }

    and_putstr(WIN_MESSAGE, ATR_BOLD, message);

    ch = 0;
    do {
        ch = (char) and_nhgetch();
        if (choices)
            ch = lowc(ch);
        else
            break;

        digit_ok = allow_num && digit(ch);
        if (ch == '\033') {
            if (strchr(choices, 'q'))
                ch = 'q';
            else if (strchr(choices, 'n'))
                ch = 'n';
            else
                ch = def;
            break;
        } else if (strchr(quitchars, ch)) {
            ch = def;
            break;
        } else if (!strchr(choices, ch) && !digit_ok) {
            and_nhbell();
            ch = (char) 0;
        } else if (ch == '#' || digit_ok) {
            char z, digit_string[2];
            int  n_len = 0;
            long value = 0;

            and_putstr_ex(WIN_MESSAGE, 1 << ATR_BOLD, "#", 1, CLR_WHITE);
            n_len++;
            digit_string[1] = '\0';
            if (ch != '#') {
                digit_string[0] = ch;
                and_putstr_ex(WIN_MESSAGE, 1 << ATR_BOLD, digit_string, 1,
                              CLR_WHITE);
                n_len++;
                value = ch - '0';
                ch = '#';
            }
            do {
                z = lowc((char) readchar());
                if (digit(z)) {
                    value = (10 * value) + (z - '0');
                    if (value < 0)
                        break;
                    digit_string[0] = z;
                    and_putstr_ex(WIN_MESSAGE, 1 << ATR_BOLD, digit_string, 0,
                                  CLR_WHITE);
                    n_len++;
                } else if (z == 'y' || strchr(quitchars, z)) {
                    if (z == '\033')
                        value = -1;
                    z = '\n';
                } else if (z == 0x7f) {
                    if (n_len <= 1) {
                        value = -1;
                        break;
                    }
                    value /= 10;
                    and_putstr_ex(WIN_MESSAGE, 1 << ATR_BOLD, digit_string,
                                  -2, CLR_WHITE);
                    n_len--;
                } else {
                    value = -1;
                    and_nhbell();
                    break;
                }
            } while (z != '\n');

            if (value > 0)
                yn_number = value;
            else if (value == 0)
                ch = 'n';
            else {
                and_putstr_ex(WIN_MESSAGE, 1 << ATR_BOLD, digit_string,
                              -n_len - 1, CLR_WHITE);
                n_len = 0;
                ch = (char) 0;
            }
        }
    } while (!ch);

    if (choices && isprint((unsigned char) ch) && ch != '#') {
        res_ch[0] = ch;
        res_ch[1] = '\0';
        and_putstr_ex(WIN_MESSAGE, 1 << ATR_BOLD, res_ch, 1, CLR_WHITE);
    } else if (!choices) {
        and_clear_nhwindow(WIN_MESSAGE);
    }

    return ch;
}

/* Internal getlin implementation with reentry for save-and-exit */
static void
and_n_getline_r(const char *question, char *buf, int nMax, int showLog,
                int reentry)
{
    jstring jstr;
    jbyteArray jq;
    const jchar *pChars;
    int n;

    jq   = create_bytearray(question);
    jstr = (jstring) JNICallO(jGetLine, jq, nMax, showLog, reentry);
    destroy_jobject(jq);

    n = (int) (*jEnv)->GetStringLength(jEnv, jstr);
    buf[0] = '\0';
    if (n > 0) {
        pChars = (*jEnv)->GetStringChars(jEnv, jstr, 0);
        if (*pChars == 0x80) {
            if (!program_state.gameover
                && program_state.something_worth_saving) {
                Strcpy(buf, "\033");
            } else {
                (*jEnv)->ReleaseStringChars(jEnv, jstr, pChars);
                destroy_jobject(jstr);
                and_n_getline_r(question, buf, nMax, showLog, 1);
                return;
            }
        } else if (*pChars == '\033') {
            Strcpy(buf, "\033");
        } else {
            jchars_to_utf8(pChars, n, buf, nMax);
        }
        (*jEnv)->ReleaseStringChars(jEnv, jstr, pChars);
    }
    destroy_jobject(jstr);
}

static void
and_getlin(const char *question, char *input)
{
    and_n_getline_r(question, input, BUFSZ, FALSE, 0);
}

void
and_getlin_log(const char *question, char *input)
{
    and_n_getline_r(question, input, BUFSZ, TRUE, 0);
}

/* -------------------------------------------------------------------------
 * askname — character / save selection
 * ---------------------------------------------------------------------- */

static void
and_askname(void)
{
    const jchar *pChars;
    jstring jstr;
    int i, n;

    char **saves = get_saved_games();
    int nSaves = 0;
    while (saves && saves[nSaves])
        nSaves++;

    jclass stringClass = (*jEnv)->FindClass(jEnv, "java/lang/String");
    jobjectArray strings = (*jEnv)->NewObjectArray(jEnv, nSaves, stringClass, 0);
    for (i = 0; i < nSaves; i++)
        (*jEnv)->SetObjectArrayElement(jEnv, strings, i,
                                       create_jstring(saves[i]));

    jstr = (jstring) JNICallO(jAskName, PL_NSIZ, strings);

    for (i = 0; i < nSaves; i++)
        destroy_jobject((*jEnv)->GetObjectArrayElement(jEnv, strings, i));
    destroy_jobject(strings);

    /* the name, then '1' for wizard mode or '0' */
    n = (int) (*jEnv)->GetStringLength(jEnv, jstr) - 1;
    svp.plname[0] = '\0';
    if (n > 0) {
        pChars = (*jEnv)->GetStringChars(jEnv, jstr, 0);
        if (*pChars == 0x80 || *pChars == '\033') {
            clearlocks();
            and_exit_nhwindows("bye");
            nh_terminate(EXIT_SUCCESS);
        }
        if (pChars[n] == '1')
            wizard = TRUE;
        jchars_to_utf8(pChars, n, svp.plname, PL_NSIZ);
        (*jEnv)->ReleaseStringChars(jEnv, jstr, pChars);
    }
    destroy_jobject(jstr);
}

/* -------------------------------------------------------------------------
 * Extended commands
 * ---------------------------------------------------------------------- */

static const char *
complete_ext_cmd(const char *base)
{
    int i, icmd = -1;

    for (i = 0; extcmdlist[i].ef_txt != (char *) 0; i++) {
        if (!strncmpi(base, extcmdlist[i].ef_txt, strlen(base))) {
            if (icmd == -1)
                icmd = i;
            else
                return 0; /* ambiguous */
        }
    }
    return (icmd >= 0) ? extcmdlist[icmd].ef_txt : 0;
}

static void
get_ext_cmd_auto(const char *query, char *bufp)
{
    int n = 0, nl = 0, c;
    const char *complete = 0;
    const int maxc = COLNO >= BUFSZ ? BUFSZ - 1 : COLNO;

    pline("%s ", query);
    bufp[n] = '\0';
    for (;;) {
        c = and_nhgetch();
        if (c == EOF || c == '\n') {
            bufp[n] = '\0';
            if (complete)
                Strcpy(bufp, complete);
            save_msg(bufp);
            break;
        }
        if (c == '\033') {
            bufp[0] = (char) c;
            bufp[1] = '\0';
            break;
        }
        if (c == 0x7f) {
            if (n > 0)
                bufp[--n] = '\0';
        } else if (' ' <= (unsigned char) c && n < maxc) {
            bufp[n]   = (char) c;
            bufp[++n] = '\0';
        }
        complete = complete_ext_cmd(bufp);
        and_putstr_ex(WIN_MESSAGE, 0, bufp, -nl - 1, CLR_WHITE);
        if (complete)
            and_putstr_ex(WIN_MESSAGE, 1 << ATR_INVERSE, complete + n, 1,
                          CLR_WHITE);
        nl = complete ? (int) strlen(complete) : n;
    }
    clear_nhwindow(WIN_MESSAGE);
}

static int
do_ext_cmd_text(void)
{
    int i;
    char buf[BUFSZ];

    get_ext_cmd_auto("#", buf);
    (void) mungspaces(buf);
    if (buf[0] == '\0' || buf[0] == '\033')
        return -1;

    for (i = 0; extcmdlist[i].ef_txt != (char *) 0; i++)
        if (!strcmpi(buf, extcmdlist[i].ef_txt))
            break;

    if (!gi.in_doagain) {
        int j;
        for (j = 0; buf[j]; j++)
            cmdq_add_key(CQ_REPEAT, buf[j]);
        cmdq_add_key(CQ_REPEAT, '\n');
    }

    if (extcmdlist[i].ef_txt == (char *) 0) {
        pline("%s: unknown extended command.", buf);
        return -1;
    }
    return i;
}

static int
do_ext_cmd_menu(boolean complete)
{
    winid win;
    int i, count, what;
    menu_item *selected = NULL;
    anything any;
    char accelerator = 'a';
    const char *ptr;

    win = and_create_nhwindow(NHW_MENU);
    and_start_menu(win, MENU_BEHAVE_STANDARD);
    for (i = 0; (ptr = extcmdlist[i].ef_txt); i++) {
        int flgs = extcmdlist[i].flags;
        if ((flgs & WIZMODECMD) && !wizard)
            continue;
        if (!complete && !(flgs & AUTOCOMPLETE) && !(flgs & WIZMODECMD))
            continue;
        any = cg.zeroany;
        any.a_int = i + 1;
        and_add_menu(win, &nul_glyphinfo, &any, accelerator, 0,
                     ATR_NONE, NO_COLOR, ptr, MENU_ITEMFLAGS_NONE);
        if      (accelerator == 'z') accelerator = 'A';
        else if (accelerator == 'Z') accelerator = 0;
        else                         accelerator++;
    }
    any = cg.zeroany;
    any.a_int = i + 1;
    if (!complete)
        and_add_menu(win, &nul_glyphinfo, &any, '*', 0,
                     ATR_NONE, NO_COLOR, _("(list everything)"),
                     MENU_ITEMFLAGS_NONE);
    and_end_menu(win, _("Extended commands"));
    count = and_select_menu(win, PICK_ONE, &selected);
    what  = (count > 0) ? selected->item.a_int - 1 : -1;
    if (selected)
        free(selected);
    and_destroy_nhwindow(win);

    return (what == any.a_int - 1) ? do_ext_cmd_menu(TRUE) : what;
}

static int
and_get_ext_cmd(void)
{
    if (equip_command) {
        int i;
        int (*func)(void) = equip_command;

        equip_command = 0;
        gm.multi = 0;
        for (i = 0; extcmdlist[i].ef_txt != (char *) 0; i++)
            if (extcmdlist[i].ef_funct == func)
                return i;
        cmdq_clear(CQ_CANNED);
        return -1;
    }
    if (!and_input_buffer_is_empty()) {
        int i;
        char *buffer = and_input_buffer_pop_all();
        for (i = 0; extcmdlist[i].ef_txt != (char *) 0; i++)
            if (!strcmpi(extcmdlist[i].ef_txt, buffer))
                return i;
    }
    if (iflags.extmenu)
        return do_ext_cmd_menu(FALSE);
    return do_ext_cmd_text();
}

/* -------------------------------------------------------------------------
 * Miscellaneous
 * ---------------------------------------------------------------------- */

static void
and_number_pad(int state)
{
    JNICallV(jSetNumPadOption, state);
}

static void
and_delay_output(void)
{
    JNICallV(jDelayOutput);
}

static void
and_mark_synch(void)
{
}

static void
and_wait_synch(void)
{
}

static void
and_update_inventory(int mode UNUSED)
{
    /* Persistent inventory not yet implemented; no-op */
}

static win_request_info *
and_ctrl_nhwindow(winid window UNUSED, int request UNUSED,
                  win_request_info *wri UNUSED)
{
    return (win_request_info *) 0;
}

#ifdef CLIPPING
static boolean
and_fire_target(void)
{
    int dx, dy, i;

    if (u.uswallow)
        return FALSE;
    for (dx = -1; dx <= 1; dx++) {
        for (dy = -1; dy <= 1; dy++) {
            if (!dx && !dy)
                continue;
            for (i = 1; i <= 8; i++) {
                coordxy nx = u.ux + i * dx, ny = u.uy + i * dy;
                struct monst *mtmp;

                if (!isok(nx, ny) || !couldsee(nx, ny)
                    || !ZAP_POS(levl[nx][ny].typ) || closed_door(nx, ny))
                    break;
                if ((mtmp = m_at(nx, ny)) != 0) {
                    if (i > 1 && canspotmon(mtmp) && !mtmp->mpeaceful
                        && !mtmp->mtame)
                        return TRUE;
                    break;
                }
            }
        }
    }
    return FALSE;
}

static void
and_cliparound(int x, int y)
{
    int objFlags = 0;
    int monMask  = 0;
    int dx, dy;
    stairway *stway;

    struct obj *otmp = svl.level.objects[u.ux][u.uy];
    if (otmp) {
        objFlags |= 1;
        if (Is_container(otmp) || otmp->otyp == STATUE) objFlags |= 2;
        if (is_edible(otmp)) objFlags |= 4;
    }

    stway = stairway_at(u.ux, u.uy);
    if (stway) {
        if (stway->up) objFlags |= 8;
        else objFlags |= 16;
    }

    {
        struct rm *lev = &levl[u.ux][u.uy];
        if (IS_ALTAR(lev->typ))   objFlags |= 32;
        if (IS_FOUNTAIN(lev->typ) || IS_SINK(lev->typ)) objFlags |= 64;
        if (IS_THRONE(lev->typ))  objFlags |= 128;
    }
    /* a hostile monster in sight, in line, past the next square */
    if (and_fire_target())
        objFlags |= 256;

    for (dx = -1; dx <= 1; dx++) {
        for (dy = -1; dy <= 1; dy++) {
            if (dx == 0 && dy == 0) continue;
            int nx = u.ux + dx, ny = u.uy + dy;
            struct monst *mtmp;

            if (isok(nx, ny) && (mtmp = svl.level.monsters[nx][ny]) != 0) {
                monMask |= (1 << ((dx + 1) + (dy + 1) * 3));
                /* a hostile monster seen next to the hero */
                if (canspotmon(mtmp) && !mtmp->mpeaceful && !mtmp->mtame)
                    objFlags |= 512;
            }
        }
    }

    JNICallV(jCliparound, x, y, (int) u.ux, (int) u.uy, objFlags, monMask);
}
#endif /* CLIPPING */

#ifdef POSITIONBAR
static void
and_update_positionbar(char *features UNUSED)
{
}
#endif

/* -------------------------------------------------------------------------
 * Color support
 * ---------------------------------------------------------------------- */

#ifdef CHANGE_COLOR
static void
and_change_color(int color_number UNUSED, long rgb UNUSED, int reverse UNUSED)
{
}

static char *
and_get_color_string(void)
{
    return (char *) 0;
}
#endif /* CHANGE_COLOR */

/* -------------------------------------------------------------------------
 * Status window
 * ---------------------------------------------------------------------- */

static void
and_set_health_color(int nhcolor)
{
    JNICallV(jSetHealthColor, nhcolor);
}

static void
and_bot_updated(void)
{
    JNICallV(jRedrawStatus);
}

static int
hl_attridx_to_attrmask(int idx)
{
    switch (idx) {
    case HL_ATTCLR_DIM:     return 1 << ATR_DIM;
    case HL_ATTCLR_BLINK:   return 1 << ATR_BLINK;
    case HL_ATTCLR_ULINE:   return 1 << ATR_ULINE;
    case HL_ATTCLR_INVERSE: return 1 << ATR_INVERSE;
    case HL_ATTCLR_BOLD:    return 1 << ATR_BOLD;
    default:                return 0;
    }
}

static int
hl_attrmask_to_attrmask(int mask)
{
    int attr = 0;
    if (mask & HL_DIM)     attr |= 1 << ATR_DIM;
    if (mask & HL_BLINK)   attr |= 1 << ATR_BLINK;
    if (mask & HL_ULINE)   attr |= 1 << ATR_ULINE;
    if (mask & HL_INVERSE) attr |= 1 << ATR_INVERSE;
    if (mask & HL_BOLD)    attr |= 1 << ATR_BOLD;
    return attr;
}

static void
and_status_init(void)
{
    (*jEnv)->CallVoidMethod(jEnv, jAppInstance, jStatusInit);
}

static void
and_status_finish(void)
{
    (*jEnv)->CallVoidMethod(jEnv, jAppInstance, jStatusFinish);
}

static void
and_status_enablefield(int fieldidx, const char *nm, const char *fmt,
                       boolean enable)
{
    status_activefields[fieldidx] = enable;

    jstring jName = (*jEnv)->NewStringUTF(jEnv, nm);
    jstring jFmt  = (*jEnv)->NewStringUTF(jEnv, fmt ? fmt : "");
    (*jEnv)->CallVoidMethod(jEnv, jAppInstance, jStatusEnableField,
                            fieldidx, jName, jFmt, (jboolean) enable);
    (*jEnv)->DeleteLocalRef(jEnv, jName);
    (*jEnv)->DeleteLocalRef(jEnv, jFmt);
}

static void
and_status_update(int idx, genericptr_t ptr, int chg, int percent, int color,
                  unsigned long *colormasks)
{
    long conditionMask = 0;
    char *text = (char *) ptr;
    jstring jValue = NULL;
    jlongArray jColorMasks = NULL;

    if (idx == BL_FLUSH || idx == BL_RESET) {
        (*jEnv)->CallVoidMethod(jEnv, jAppInstance, jStatusUpdate,
                                idx, NULL, (jlong) 0L, chg, percent, color,
                                NULL);
        return;
    }

    if (idx == BL_CONDITION) {
        long *condptr = (long *) ptr;
        conditionMask = condptr ? *condptr : 0L;
        active_conditions = (unsigned long) conditionMask;
        cond_hilites = colormasks;

        if (colormasks) {
            jColorMasks = (*jEnv)->NewLongArray(jEnv, BL_ATTCLR_MAX);
            if (jColorMasks) {
                jlong temp[BL_ATTCLR_MAX];
                int i;
                for (i = 0; i < BL_ATTCLR_MAX; i++)
                    temp[i] = (jlong) colormasks[i];
                (*jEnv)->SetLongArrayRegion(jEnv, jColorMasks, 0,
                                           BL_ATTCLR_MAX, temp);
            }
        }
        (*jEnv)->CallVoidMethod(jEnv, jAppInstance, jStatusUpdate,
                                idx, NULL, (jlong) conditionMask,
                                chg, percent, color, jColorMasks);
        if (jColorMasks)
            (*jEnv)->DeleteLocalRef(jEnv, jColorMasks);
        return;
    }

    /* BL_WEAPON, BL_ARMOR, BL_TERRAIN and all regular fields: pass as string */
    if (text && status_activefields[idx]) {
        /* BL_GOLD is "$:123" or "\GXXXXNNNN:123"; pass only the amount,
           since the Java side adds its own "$:" label */
        if (idx == BL_GOLD) {
            char *colon = strchr(text, ':');

            if (colon)
                text = colon + 1;
        }

        /* Cache color for the C-side status rendering path */
        status_colors[idx] = color;

        if (idx == BL_HP) {
            static int last_hp = -1;
            int hp = atoi(text);

            if (last_hp > 0 && hp < last_hp && !program_state.gameover)
                theme_sound("hurt");
            last_hp = hp;
        }

        /* how serious the hunger or the load is, for the interface */
        if (idx == BL_HUNGER)
            percent = u.uhs;
        else if (idx == BL_CAP)
            percent = near_capacity();

        jValue = create_jstring(text);
        (*jEnv)->CallVoidMethod(jEnv, jAppInstance, jStatusUpdate,
                                idx, jValue, (jlong) 0L,
                                chg, percent, color, NULL);
        (*jEnv)->DeleteLocalRef(jEnv, jValue);
    }
}

/* -------------------------------------------------------------------------
 * C-side status rendering (fallback / used by and_bot_updated)
 * ---------------------------------------------------------------------- */

static int
get_condition_color(unsigned long cond_mask)
{
    int i;
    if (!cond_hilites) return CLR_WHITE;
    for (i = 0; i < CLR_MAX; i++)
        if (cond_hilites[i] & cond_mask)
            return i;
    return CLR_WHITE;
}

static int
get_condition_attr(unsigned long cond_mask)
{
    int i, attr = 0;
    if (!cond_hilites) return 0;
    for (i = CLR_MAX; i < BL_ATTCLR_MAX; i++)
        if (cond_hilites[i] & cond_mask)
            attr |= hl_attridx_to_attrmask(i);
    return attr;
}

static void
print_conditions(const char **names)
{
    int i;
    for (i = 0; i < LEGACY_COND_COUNT; i++) {
        unsigned long cond_mask = 1UL << i;
        if (active_conditions & cond_mask) {
            int color = get_condition_color(cond_mask);
            int attr  = get_condition_attr(cond_mask);
            and_putstr_ex(WIN_STATUS, ATR_NONE, " ", 0, CLR_WHITE);
            and_putstr_ex(WIN_STATUS, attr, names[i], 0, color);
        }
    }
}

static void
print_status_field(int idx, boolean first_field)
{
    const char *val;

    if (!status_activefields[idx])
        return;
    val = status_vals[idx];
    if (!val)
        return;

    if (first_field && *val == ' ')
        val++;
    else if (idx == BL_LEVELDESC && !first_field)
        and_putstr_ex(WIN_STATUS, ATR_NONE, " ", 0, CLR_WHITE);

    while (*val == ' ') {
        and_putstr_ex(WIN_STATUS, ATR_NONE, " ", 0, CLR_WHITE);
        val++;
    }

    if (idx == BL_CONDITION) {
        print_conditions(cond_names);
    } else {
        int attr  = (status_colors[idx] >> 8) & 0xFF;
        int color = status_colors[idx] & 0xFF;

        if (idx == BL_HP) {
            and_set_health_color(color);
        } else if (idx == BL_HPMAX && color == NO_COLOR
                   && attr == ATR_NONE && status_activefields[BL_HP]) {
            attr  = (status_colors[BL_HP] >> 8) & 0xFF;
            color = status_colors[BL_HP] & 0xFF;
        } else if (idx == BL_ENEMAX && color == NO_COLOR
                   && attr == ATR_NONE && status_activefields[BL_ENE]) {
            attr  = (status_colors[BL_ENE] >> 8) & 0xFF;
            color = status_colors[BL_ENE] & 0xFF;
        }
        and_putstr_ex(WIN_STATUS, hl_attrmask_to_attrmask(attr), val, 0,
                      color);
    }
}

/* Redraw status lines using C-side putstr (backup path) */
void
and_status_flush(void)
{
    static enum statusfields fieldorder_line1[] = {
        BL_TITLE, BL_STR, BL_DX, BL_CO, BL_IN, BL_WI, BL_CH,
        BL_ALIGN, BL_SCORE, BL_FLUSH
    };
    static enum statusfields fieldorder_line2[] = {
        BL_LEVELDESC, BL_GOLD, BL_HP, BL_HPMAX, BL_ENE, BL_ENEMAX,
        BL_AC, BL_XP, BL_EXP, BL_HD, BL_TIME, BL_HUNGER, BL_CAP,
        BL_CONDITION, BL_FLUSH
    };

    int i;
    enum statusfields idx;

    curs(WIN_STATUS, 1, 0);
    for (i = 0; (idx = fieldorder_line1[i]) != BL_FLUSH; ++i)
        print_status_field(idx, i == 0);

    curs(WIN_STATUS, 1, 1);
    for (i = 0; (idx = fieldorder_line2[i]) != BL_FLUSH; ++i)
        print_status_field(idx, i == 0);

    and_bot_updated();
}

/* -------------------------------------------------------------------------
 * Message history
 * ---------------------------------------------------------------------- */

void
save_msg(const char *msg)
{
    if (!msg || !*msg || !strcmp("Restoring save file...", msg)
        || !strcmp(_("Restoring save file..."), msg))
        return;
    if (msghistory[msghistory_idx])
        free(msghistory[msghistory_idx]);
    msghistory[msghistory_idx] = strdup(msg);
    msghistory_idx = add_msghistory_idx(msghistory_idx);
}

static char *
and_getmsghistory(boolean init)
{
    if (init) {
        msghistory_idx0 = msghistory_idx;
        for (;;) {
            if (msghistory[msghistory_idx0])
                return msghistory[msghistory_idx0];
            msghistory_idx0 = add_msghistory_idx(msghistory_idx0);
            if (msghistory_idx0 == msghistory_idx)
                return 0;
        }
    } else {
        msghistory_idx0 = add_msghistory_idx(msghistory_idx0);
        if (msghistory_idx0 == msghistory_idx)
            return 0;
        return msghistory[msghistory_idx0];
    }
}

static void
and_putmsghistory(const char *msg, boolean restoring)
{
    if (!msg) return;
    if (restoring) {
        restoring_msghistory = TRUE;
        and_putstr(WIN_MESSAGE, ATR_NONE, msg);
        restoring_msghistory = FALSE;
    }
}

/* -------------------------------------------------------------------------
 * Sound support
 * ---------------------------------------------------------------------- */

int
doshowlog(void)
{
    JNICallV(jShowLog, 0);
    return 0;
}

#ifdef USER_SOUNDS
void
load_usersound(const char *filename)
{
    jbyteArray jstr = create_bytearray(filename);
    JNICallV(jLoadSound, jstr);
    destroy_jobject(jstr);
}

void
play_usersound(const char *filename, int volume)
{
    jbyteArray jstr = create_bytearray(filename);
    JNICallV(jPlaySound, jstr, volume);
    destroy_jobject(jstr);
}
#endif /* USER_SOUNDS */

/* -------------------------------------------------------------------------
 * Dumplog directory
 * ---------------------------------------------------------------------- */

#ifdef DUMPLOG
void
and_get_dumplog_dir(char *buf)
{
    jstring jstr;
    const jchar *pChars;
    int i, n;

    jstr = (jstring) JNICallO(jGetDumplogDir);
    n = (int) (*jEnv)->GetStringLength(jEnv, jstr);

    if (n > 0 && n < BUFSZ - 1) {
        pChars = (*jEnv)->GetStringChars(jEnv, jstr, 0);
        for (i = 0; i < n; i++)
            buf[i] = (char) pChars[i];
        (*jEnv)->ReleaseStringChars(jEnv, jstr, pChars);
        if (buf[n - 1] != '/')
            buf[n++] = '/';
    } else {
        n = 0;
    }
    buf[n] = '\0';
    destroy_jobject(jstr);
}
#endif /* DUMPLOG */
