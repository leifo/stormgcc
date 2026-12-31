/* Linux host adapter for the standalone cc1 build. No StormShell or ARexx. */
#include "config.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <ctype.h>
#include "stormsupport.h"
char *amiga2unix(const char *s){return (char *)s;}
/* The legacy cccp preprocessor is outside this build. */
char *getpwd_amiga(void){return getcwd(NULL,0);}
#define STRPTR char *
#define FilePart(s) (strrchr(s,'/')?strrchr(s,'/')+1:(s))
char *fileAsSymbol(const char *file)
{
	static char s [256];
	int i;

	strncpy(s, (const char*)FilePart((STRPTR)file), 256);
	s[255] = 0;

	for (i=strlen(s)-1; i>=0; i--)
	{
		if (!isalpha((unsigned char)s[i]))
		{
			s[i] = '_';
		}
	}
	return s;
}


void removeQuotationMarks(char *str)
{
    if(*str == '\"')
    {
        char c;
        int i, o = 1;
        for(i=0; ; i++)
        {
            c = str[i + o];
            if(c == 0)
            {
                str[i] = 0;
                break;
            }
            else if(c == '\"')
            {
                o++;
                i--;
            }
            else
            {
                str[i] = c;
            }
        }
    }
}


char *errportname = NULL;
const char *errportfile = NULL;
const char *errportsource = NULL;
int errportline = -1;
int errportkind = ERRKIND_MESSAGE;
char errportmessage[4096];



int storminit(void){return 1;}
void stormMessage(char *s){fprintf(stderr,"%s",s);}
void stormsendf(const char *p,const char *fmt,...){}
void stormvsendf(const char *p,const char *fmt,va_list args){}
void stormsendfKFL(int k,const char *f,int l,const char *fmt,...){}
void stormvsendfKFL(int k,const char *f,int l,const char *fmt,va_list args){}
