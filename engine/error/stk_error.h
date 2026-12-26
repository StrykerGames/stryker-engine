#ifndef STK_ERROR_H
#define STK_ERROR_H

/* Why something failed, in plain English. The engine never prints anything itself: your program decides whether to show
   this, log it or ignore it.

   Start with StkError error = { 0 }; and pass &error to any function that asks for one, or NULL if you do not want to
   know. It is only written to when there is something to say, so one can be shared by several calls in a row. */
typedef struct StkError {
    char text[1024]; /* Empty if nothing went wrong. A longer message is cut short. */
} StkError;

/* Fills in the text, with a format as for printf. Does nothing if error is NULL. For the engine parts, and for plugins
   that want to report errors the same way. */
void stk_error_set(StkError *error, const char *format, ...);

#endif
