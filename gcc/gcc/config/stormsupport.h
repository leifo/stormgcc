#ifndef STORMSUPPORT_H
#define STORMSUPPORT_H

#include <stdarg.h>


/*
** replace leading '/' with '../'
*/
char *amiga2unix(const char*);

/*
** concatenate a path.
*/
void catPath(char *path, const char *file);

/*
** get the name of the current working-directory
** in an AmigaOS-Style.
*/
char *getpwd_amiga(void);

/*
** rebuild a filename so that it's suitable
** for the usage as a symbol.
*/
char *fileAsSymbol(const char *file);

/*
** remove the quotation marks from a string.
** the string might be modified by this operation.
*/
void removeQuotationMarks(char *str);

/*
** call this a the very beginning.
** returns 0 on failure.
*/
int storminit(void);

/*
** set this to the name of the AREXX-port
** where the messages should be send to,
** e.g. STORMSHELL.
*/
extern char *errportname;

/*
** set these for additional information
** to be displays in the Storm-Errorwindow.
*/
extern const char *errportfile;
extern const char *errportsource;
extern int errportline;
extern int errportkind;
extern char errportmessage[];

enum { ERRKIND_MESSAGE, ERRKIND_FATAL, ERRKIND_ERROR, ERRKIND_WARNING };

/*
** call this to show a message.
*/
void stormMessage(char *errstr);


void stormsendf(const char *portname, const char *format, ...);
void stormvsendf(const char *portname, const char *format, va_list args);

void stormsendfKFL(int kind, const char *file, int line, const char *format, ...);
void stormvsendfKFL(int kind, const char *file, int line, const char *format, va_list args);

#endif  /* STORMSUPPORT_H */
