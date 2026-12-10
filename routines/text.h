CreateIText(struct IntuiText  *str,
            SHORT             left,
            SHORT             top,
            UBYTE             *mesg)
;
ReqMessage(struct Window *wind,
           char          *string,
           int           flag)
;
ReqMessage2(struct Window *wind,
            char          *string1,
            char          *string2,
            int           flag)
;
ReqMessage3(struct Window *wind,
            char          *string1,
            char          *string2,
            char          *string3,
            int           flag)
;
ReqMessage4(struct Window *wind,
            char          *string1,
            char          *string2,
            char          *string3,
            char          *string4,
            int           flag)
;
CheckExt(struct Window *wind,
         char          *string,
         char          *ext)
;
