#ifndef STORMERRHANDLING_H
#define STORMERRHANDLING_H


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
extern char *errportfile;
extern char *errportsource;
extern int errportline;
extern int errportkind;

enum {ERRKIND_MESSAGE, ERRKIND_FATAL, ERRKIND_ERROR, ERRKIND_WARNING};


/*
** call this to show a message.
*/
void stormMessage(char *errstr);


#endif  /* STORMERRHANDLING_H */

