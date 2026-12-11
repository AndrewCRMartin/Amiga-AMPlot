int CreateIText(struct IntuiText  *str,
                SHORT             left,
                SHORT             top,
                UBYTE             *mesg)
;
int ReqMessage(struct Window *wind,
               char          *string,
               int           flag)
;
int ReqMessage2(struct Window *wind,
                char          *string1,
                char          *string2,
                int           flag)
;
int ReqMessage3(struct Window *wind,
                char          *string1,
                char          *string2,
                char          *string3,
                int           flag)
;
int ReqMessage4(struct Window *wind,
                char          *string1,
                char          *string2,
                char          *string3,
                char          *string4,
                int           flag)
;
int CheckExt(struct Window *wind,
             char          *string,
             char          *ext)
;
