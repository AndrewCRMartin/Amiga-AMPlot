/* Fonts: graphics.library OpenFont/SetFont/CloseFont and diskfont.library
 * OpenDiskFont/AvailFonts.
 *
 * Installed fonts. Built with FreeType and fontconfig
 * (SHIM_HAVE_SYSTEM_FONTS, set by CMakeLists.txt when they are found),
 * a font name is looked up among the fonts installed on the system, as
 * fc-match would, and the font found is drawn at the size asked for:
 *
 *  - ".font" is dropped (more than once: AMPlot adds one to a name from
 *    its AMPlot.ftrans whether it has one or not) and '_' read as a
 *    space, so a name with no
 *    spaces (as AMPlot's AMPlot.ftrans needs) can still name any
 *    family: "DejaVu_Serif.font".
 *  - Anything after a '-' is the style: words bold, italic, oblique,
 *    light, medium, black/heavy and condensed are understood (roman,
 *    regular and the rest are ignored): "helvetica-boldoblique.font".
 *  - A name with a ':' in it is a fontconfig pattern as it stands:
 *    "DejaVu Sans:bold:slant=italic".
 *  - fontconfig's own aliases apply: Times, Helvetica, Courier, Symbol
 *    find their usual metric-compatible fonts (AMPlot turns PostScript
 *    Times-Roman into "times.font").
 *  - The 35 standard PostScript fonts, by their PostScript names
 *    ("Times-BoldItalic", "AvantGarde-Demi", "ZapfChancery-MediumItalic"),
 *    find the URW fonts made to match them (Nimbus Roman, URW Gothic,
 *    ...) in that style, or failing them fontconfig's aliases for the
 *    family (shim_psfonts below; HostFontRequest() offers them).
 *  - "topaz" (any style or size) is the shim's built-in font, below.
 *  - A family that is not installed, and that fontconfig has no alias
 *    for, is not found: OpenDiskFont() fails, as on the Amiga for a font
 *    not in FONTS:, and the program uses its own fallback (AMPlot: Times,
 *    so an Amiga AMPlot.ftrans naming "CGTimes" still gives a Times).
 *
 * Sizes are Amiga sizes: ta_YSize is the font's height in pixels,
 * ascent plus descent, so a font is scaled until that fits. Glyphs are
 * drawn one bit deep (no antialiasing), in the RastPort's pens and
 * draw mode, as Amiga bitmap fonts are; when the screen is shown
 * enlarged, an antialiased copy at that size is shown over them
 * (shim_font_text()). Text() and TextLength() use the
 * real, proportional advances; tf_XSize (so TxWidth) is the width of a
 * '0'. Characters are Latin-1, which is Unicode's first 256.
 *
 * AMIGA_SYSTEM_FONTS=0 in the environment turns installed fonts off,
 * as does building without FreeType and fontconfig: then every font is
 * the built-in one.
 *
 * The built-in font: the 8x8 font of shim_graphics.c, scaled to the
 * size asked for (ta_YSize), as 2.0's diskfont.library scales a bitmap
 * font it has no designed size of: tf_YSize is that size, tf_XSize the
 * same (the font's cells are square), tf_Baseline scaled to match. Only
 * size 8 is FPF_DESIGNED.
 *
 * Intuition's own text (menus, gadgets, requesters, IntuiTexts) is
 * always drawn in the built-in font at 8x8: IntuiText's ITextFont is
 * not looked at.
 *
 * The name asked for is kept in tf_Message.mn_Node.ln_Name. AvailFonts()
 * lists only the built-in font, as "topaz.font" 8, in memory. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <proto/graphics.h>
#include <proto/diskfont.h>
#include <amiga_host.h>
#include "shim_internal.h"

#ifdef SHIM_HAVE_SYSTEM_FONTS
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_SIZES_H
#include <fontconfig/fontconfig.h>
#endif

#define SHIM_FONT_NAME "topaz.font"
#define SHIM_FONT_MAX  255             /* tallest size given            */

/* A glyph of an installed font, one byte a pixel (0 or 1; a fine
 * glyph's: coverage, 0 to 255) */
struct ShimGlyph {
   int    w, h;                        /* bitmap size                   */
   int    left, top;                   /* bitmap offset from the pen    */
   int    advance;                     /* pen movement                  */
   UBYTE *bits;
};

/* A TextFont from OpenFont(), with what the shim needs to draw it. The
 * TextFont comes first, so the two pointers are the same. */
struct ShimFont {
   struct TextFont   tf;
   struct ShimFont  *next;             /* all open fonts                */
#ifdef SHIM_HAVE_SYSTEM_FONTS
   FT_Face           face;             /* NULL: the built-in font       */
   int               ascent;           /* rows above the baseline       */
   struct ShimGlyph *glyph[256];       /* made as first drawn           */
   FT_Size           size;             /* the font's own size           */
   FT_Size           fsize;            /* fy times it, for fine text    */
   int               fy;               /* fsize's size (0: none yet)    */
   int               fdescent;         /* fsize's rows below baseline   */
   struct ShimGlyph *fglyph[256];      /* antialiased, at fsize         */
#endif
};

static struct ShimFont *fonts = NULL;

/* The shim's font behind a TextFont, if it is one of ours */
static struct ShimFont *shim_font_of(struct TextFont *tf)
{
   struct ShimFont *f;
   for(f = fonts; f; f = f->next)
      if(&f->tf == tf) return(f);
   return(NULL);
}

/* ================================================================ */
/* The standard PostScript fonts                                     */
/* ================================================================ */
/* The 35 fonts every PostScript printer (and Ghostscript) has, by
 * family: the PostScript name, the style as the user sees it, and the
 * URW font made to match (family and fontconfig style). alias is a
 * family fontconfig knows the font by, if the URW one is missing. */
#define PSF(f, a, u, s1,n1,f1, s2,n2,f2, s3,n3,f3, s4,n4,f4) \
   { f, a, u, { { s1, n1, f1 }, { s2, n2, f2 }, { s3, n3, f3 }, \
                { s4, n4, f4 } } }
const struct ShimPSFamily shim_psfonts[] = {
   PSF("Times", "Times", "Nimbus Roman",
       "Times-Roman", "Regular", "Regular",
       "Times-Italic", "Italic", "Italic",
       "Times-Bold", "Bold", "Bold",
       "Times-BoldItalic", "Bold Italic", "Bold Italic"),
   PSF("Helvetica", "Helvetica", "Nimbus Sans",
       "Helvetica", "Regular", "Regular",
       "Helvetica-Oblique", "Oblique", "Italic",
       "Helvetica-Bold", "Bold", "Bold",
       "Helvetica-BoldOblique", "Bold Oblique", "Bold Italic"),
   PSF("Helvetica Narrow", "Helvetica Narrow", "Nimbus Sans Narrow",
       "Helvetica-Narrow", "Regular", "Regular",
       "Helvetica-Narrow-Oblique", "Oblique", "Oblique",
       "Helvetica-Narrow-Bold", "Bold", "Bold",
       "Helvetica-Narrow-BoldOblique", "Bold Oblique", "Bold Oblique"),
   PSF("Courier", "Courier", "Nimbus Mono PS",
       "Courier", "Regular", "Regular",
       "Courier-Oblique", "Oblique", "Italic",
       "Courier-Bold", "Bold", "Bold",
       "Courier-BoldOblique", "Bold Oblique", "Bold Italic"),
   PSF("Avant Garde", "ITC Avant Garde Gothic", "URW Gothic",
       "AvantGarde-Book", "Book", "Book",
       "AvantGarde-BookOblique", "Book Oblique", "Book Oblique",
       "AvantGarde-Demi", "Demi", "Demi",
       "AvantGarde-DemiOblique", "Demi Oblique", "Demi Oblique"),
   PSF("Bookman", "ITC Bookman", "URW Bookman",
       "Bookman-Light", "Light", "Light",
       "Bookman-LightItalic", "Light Italic", "Light Italic",
       "Bookman-Demi", "Demi", "Demi",
       "Bookman-DemiItalic", "Demi Italic", "Demi Italic"),
   PSF("New Century Schoolbook", "New Century Schoolbook", "C059",
       "NewCenturySchlbk-Roman", "Roman", "Roman",
       "NewCenturySchlbk-Italic", "Italic", "Italic",
       "NewCenturySchlbk-Bold", "Bold", "Bold",
       "NewCenturySchlbk-BoldItalic", "Bold Italic", "Bold Italic"),
   PSF("Palatino", "Palatino", "P052",
       "Palatino-Roman", "Roman", "Roman",
       "Palatino-Italic", "Italic", "Italic",
       "Palatino-Bold", "Bold", "Bold",
       "Palatino-BoldItalic", "Bold Italic", "Bold Italic"),
   PSF("Symbol", "Symbol", "Standard Symbols PS",
       "Symbol", "Regular", "Regular", NULL, NULL, NULL,
       NULL, NULL, NULL, NULL, NULL, NULL),
   PSF("Zapf Chancery", "ITC Zapf Chancery", "Z003",
       "ZapfChancery-MediumItalic", "Medium Italic", "Medium Italic",
       NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL),
   PSF("Zapf Dingbats", "ITC Zapf Dingbats", "D050000L",
       "ZapfDingbats", "Regular", "Regular", NULL, NULL, NULL,
       NULL, NULL, NULL, NULL, NULL, NULL),
   { NULL, NULL, NULL, { { NULL, NULL, NULL } } }
};
#undef PSF

/* A standard PostScript font by name (any case; "Times" alone is
 * Times-Roman, as AMPlot reads it): its family, *style set to which */
const struct ShimPSFamily *shim_psfont_find(const char *name, int *style)
{
   const struct ShimPSFamily *f;
   int s;
   if(!name) return(NULL);
   if(!strcasecmp(name, "Times")) name = "Times-Roman";
   for(f = shim_psfonts; f->family; f++)
      for(s = 0; s < 4 && f->style[s].psname; s++)
         if(!strcasecmp(name, f->style[s].psname))
         {
            if(style) *style = s;
            return(f);
         }
   return(NULL);
}

/* ================================================================ */
/* Installed fonts                                                   */
/* ================================================================ */
#ifdef SHIM_HAVE_SYSTEM_FONTS
static FT_Library ft_lib;
static int        ft_state = 0;        /* 0 untried, 1 ready, -1 none   */

static int system_fonts(void)
{
   const char *env;
   if(ft_state) return(ft_state > 0);
   ft_state = -1;
   env = getenv("AMIGA_SYSTEM_FONTS");
   if(env && (!strcmp(env, "0") || !strcasecmp(env, "no") ||
              !strcasecmp(env, "off")))
      return(0);
   if(!FcInit()) return(0);
   if(FT_Init_FreeType(&ft_lib)) return(0);
   ft_state = 1;
   return(1);
}

/* Style words after the '-' of "family-style" */
static void add_style(FcPattern *pat, const char *style)
{
   char s[128];
   size_t i;
   for(i = 0; style[i] && i < sizeof(s) - 1; i++)
      s[i] = (char)tolower((unsigned char)style[i]);
   s[i] = '\0';
   if(strstr(s, "bold") && strstr(s, "semi"))
      FcPatternAddInteger(pat, FC_WEIGHT, FC_WEIGHT_DEMIBOLD);
   else if(strstr(s, "bold"))
      FcPatternAddInteger(pat, FC_WEIGHT, FC_WEIGHT_BOLD);
   else if(strstr(s, "black") || strstr(s, "heavy"))
      FcPatternAddInteger(pat, FC_WEIGHT, FC_WEIGHT_BLACK);
   else if(strstr(s, "light"))
      FcPatternAddInteger(pat, FC_WEIGHT, FC_WEIGHT_LIGHT);
   else if(strstr(s, "medium") || strstr(s, "demi"))
      FcPatternAddInteger(pat, FC_WEIGHT, FC_WEIGHT_MEDIUM);
   if(strstr(s, "italic"))
      FcPatternAddInteger(pat, FC_SLANT, FC_SLANT_ITALIC);
   else if(strstr(s, "oblique"))
      FcPatternAddInteger(pat, FC_SLANT, FC_SLANT_OBLIQUE);
   if(strstr(s, "condensed") || strstr(s, "narrow"))
      FcPatternAddInteger(pat, FC_WIDTH, FC_WIDTH_CONDENSED);
}

/* A fontconfig pattern for a standard PostScript font: the URW font in
 * its style, else the family's alias in a style like it */
static FcPattern *psfont_pattern(const struct ShimPSFamily *f, int s)
{
   FcPattern *pat = FcPatternCreate();
   if(!pat) return(NULL);
   FcPatternAddString(pat, FC_FAMILY, (const FcChar8 *)f->urw);
   FcPatternAddString(pat, FC_FAMILY, (const FcChar8 *)f->alias);
   FcPatternAddString(pat, FC_STYLE, (const FcChar8 *)f->style[s].fcstyle);
   add_style(pat, f->style[s].label);
   return(pat);
}

/* The font fontconfig gives a standard PostScript font: a pattern for
 * cairo_ft_font_face_create_for_pattern() (amiga_gtk.c), or NULL. The
 * caller destroys it with FcPatternDestroy(). */
void *shim_psfont_match(const char *psname)
{
   const struct ShimPSFamily *f;
   FcPattern *pat, *match;
   FcResult   res;
   int        s;
   if(!(f = shim_psfont_find(psname, &s)) || !(pat = psfont_pattern(f, s)))
      return(NULL);
   FcConfigSubstitute(NULL, pat, FcMatchPattern);
   FcDefaultSubstitute(pat);
   match = FcFontMatch(NULL, pat, &res);
   FcPatternDestroy(pat);
   return(match);
}
/* The file fontconfig picks for a pattern, or NULL. The caller frees it. */
static char *match_file(FcPattern *pat, int *index)
{
   FcPattern *match;
   FcResult   res;
   FcChar8   *path;
   char      *file = NULL;

   FcPatternAddBool(pat, FC_OUTLINE, FcTrue);       /* scalable, if any */
   FcConfigSubstitute(NULL, pat, FcMatchPattern);
   FcDefaultSubstitute(pat);
   if(!(match = FcFontMatch(NULL, pat, &res))) return(NULL);
   if(FcPatternGetString(match, FC_FILE, 0, &path) == FcResultMatch)
   {
      file = strdup((const char *)path);
      if(FcPatternGetInteger(match, FC_INDEX, 0, index) != FcResultMatch)
         *index = 0;
   }
   FcPatternDestroy(match);
   return(file);
}

/* Whether fontconfig knows a family: some installed font has it, or it
 * is an alias that leads somewhere other than the default font (which
 * is what a name it knows nothing of gets) */
static int known_family(const char *family, const char *file, int index)
{
   static char *dflt = NULL;
   static int   dflt_index = 0, tried = 0;
   FcPattern   *pat;
   FcObjectSet *os;
   FcFontSet   *fs;
   int          n = 0;

   if((pat = FcPatternCreate()) != NULL)
   {
      FcPatternAddString(pat, FC_FAMILY, (const FcChar8 *)family);
      if((os = FcObjectSetBuild(FC_FAMILY, (char *)NULL)) != NULL)
      {
         if((fs = FcFontList(NULL, pat, os)) != NULL)
         {
            n = fs->nfont;
            FcFontSetDestroy(fs);
         }
         FcObjectSetDestroy(os);
      }
      FcPatternDestroy(pat);
   }
   if(n > 0) return(1);
   if(!tried)
   {
      tried = 1;
      if((pat = FcPatternCreate()) != NULL)
      {
         FcPatternAddString(pat, FC_FAMILY,
                            (const FcChar8 *)"shim no such font family");
         dflt = match_file(pat, &dflt_index);
         FcPatternDestroy(pat);
      }
   }
   return(!dflt || strcmp(dflt, file) || dflt_index != index);
}

/* The file (and face in it) fontconfig picks for an Amiga font name,
 * or NULL. *builtin is set for "topaz", *unknown for a family that is
 * not installed (above). The caller frees the name. */
static char *find_font(const char *amiga, int *index, int *builtin,
                       int *unknown)
{
   char       name[256], *dash = NULL, *file;
   size_t     n;
   FcPattern *pat;
   size_t     i;
   int        pattern, s;
   const struct ShimPSFamily *psf;

   *builtin = *unknown = 0;
   snprintf(name, sizeof(name), "%s", amiga);
   while((n = strlen(name)) > 5 && !strcasecmp(name + n - 5, ".font"))
      name[n - 5] = '\0';
   if((psf = shim_psfont_find(name, &s)) != NULL)
   {
      if(!(pat = psfont_pattern(psf, s))) return(NULL);
      file = match_file(pat, index);
      FcPatternDestroy(pat);
      return(file);
   }
   for(i = 0; name[i]; i++) if(name[i] == '_') name[i] = ' ';
   pattern = strchr(name, ':') != NULL;

   if(pattern)
      pat = FcNameParse((const FcChar8 *)name);
   else
   {
      if((dash = strchr(name, '-')) != NULL) *dash++ = '\0';
      if(!strcasecmp(name, "topaz")) { *builtin = 1; return(NULL); }
      if(!(pat = FcPatternCreate())) return(NULL);
      if(name[0]) FcPatternAddString(pat, FC_FAMILY, (FcChar8 *)name);
      if(dash) add_style(pat, dash);
   }
   if(!pat) return(NULL);
   file = match_file(pat, index);
   FcPatternDestroy(pat);
   /* A family named outright must exist (a pattern is taken as given) */
   if(file && !pattern && name[0] && !known_family(name, file, *index))
   {
      free(file);
      *unknown = 1;
      return(NULL);
   }
   return(file);
}

/* Size the face so its height (ascent + descent) is `size` pixels.
 * Returns the rows above the baseline, or -1. */
static int size_face(FT_Face face, int size)
{
   if(FT_IS_SCALABLE(face))
   {
      long span = (long)face->ascender - (long)face->descender;
      long em;
      if(span <= 0) span = face->units_per_EM;
      em = ((long)size * face->units_per_EM + span / 2) / span;
      if(em < 1) em = 1;
      if(FT_Set_Pixel_Sizes(face, 0, (FT_UInt)em)) return(-1);
   }
   else
   {
      /* Bitmap only: the strike nearest the size */
      int i, best = 0;
      if(face->num_fixed_sizes <= 0) return(-1);
      for(i = 1; i < face->num_fixed_sizes; i++)
         if(abs(face->available_sizes[i].height - size) <
            abs(face->available_sizes[best].height - size))
            best = i;
      if(FT_Select_Size(face, best)) return(-1);
   }
   return((int)((face->size->metrics.ascender + 32) >> 6));
}

static struct ShimGlyph *glyph_of(struct ShimFont *f, unsigned char c)
{
   struct ShimGlyph *g;
   FT_GlyphSlot      slot;
   int               r, b;

   if(f->glyph[c]) return(f->glyph[c]);
   if(!(g = calloc(1, sizeof(*g)))) return(NULL);
   if(!FT_Load_Char(f->face, c, FT_LOAD_RENDER | FT_LOAD_TARGET_MONO |
                                FT_LOAD_MONOCHROME))
   {
      FT_Bitmap *bm = &(slot = f->face->glyph)->bitmap;
      g->w       = (int)bm->width;
      g->h       = (int)bm->rows;
      g->left    = slot->bitmap_left;
      g->top     = slot->bitmap_top;
      g->advance = (int)((slot->advance.x + 32) >> 6);
      if(g->w > 0 && g->h > 0 &&
         (g->bits = malloc((size_t)g->w * (size_t)g->h)) != NULL)
      {
         for(r = 0; r < g->h; r++)
         {
            const unsigned char *row = bm->buffer + (long)r * bm->pitch;
            for(b = 0; b < g->w; b++)
               g->bits[r * g->w + b] =
                  (UBYTE)(bm->pixel_mode == FT_PIXEL_MODE_MONO
                          ? (row[b >> 3] >> (7 - (b & 7))) & 1
                          : row[b] >= 128);
         }
      }
      else g->w = g->h = 0;
   }
   f->glyph[c] = g;
   return(g);
}

/* A glyph at `size` (the font's size times fy, in fine pixels),
 * antialiased, for fine text */
static void free_fine_glyphs(struct ShimFont *f)
{
   int i;
   for(i = 0; i < 256; i++)
      if(f->fglyph[i])
      {
         free(f->fglyph[i]->bits);
         free(f->fglyph[i]);
         f->fglyph[i] = NULL;
      }
}

static struct ShimGlyph *fine_glyph_of(struct ShimFont *f, unsigned char c,
                                       int size)
{
   struct ShimGlyph *g;
   FT_GlyphSlot      slot;
   int               r, b;

   if(size != f->fy)
   {
      free_fine_glyphs(f);
      if(!f->fsize && FT_New_Size(f->face, &f->fsize)) return(NULL);
      FT_Activate_Size(f->fsize);
      if(!FT_IS_SCALABLE(f->face) ||
         size_face(f->face, size) < 0)
      {
         FT_Activate_Size(f->size);
         return(NULL);
      }
      f->fdescent = (int)((-f->face->size->metrics.descender + 32) >> 6);
      FT_Activate_Size(f->size);
      f->fy = size;
   }
   if(f->fglyph[c]) return(f->fglyph[c]);
   if(!(g = calloc(1, sizeof(*g)))) return(NULL);
   FT_Activate_Size(f->fsize);
   if(!FT_Load_Char(f->face, c, FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT))
   {
      FT_Bitmap *bm = &(slot = f->face->glyph)->bitmap;
      g->w       = (int)bm->width;
      g->h       = (int)bm->rows;
      g->left    = slot->bitmap_left;
      g->top     = slot->bitmap_top;
      g->advance = (int)((slot->advance.x + 32) >> 6);
      if(g->w > 0 && g->h > 0 &&
         (g->bits = malloc((size_t)g->w * (size_t)g->h)) != NULL)
      {
         for(r = 0; r < g->h; r++)
         {
            const unsigned char *row = bm->buffer + (long)r * bm->pitch;
            for(b = 0; b < g->w; b++)
               g->bits[r * g->w + b] =
                  (UBYTE)(bm->pixel_mode == FT_PIXEL_MODE_MONO
                          ? ((row[b >> 3] >> (7 - (b & 7))) & 1) * 255
                          : row[b]);
         }
      }
      else g->w = g->h = 0;
   }
   FT_Activate_Size(f->size);
   f->fglyph[c] = g;
   return(g);
}

/* Open an installed font for `name`, into f. 1 if it was; 0 if the
 * caller should use the built-in font (installed fonts are off, it is
 * "topaz", or the font would not load); -1 if there is no such font. */
static int open_system_font(struct ShimFont *f, const char *name, int size)
{
   char *file;
   int   index = 0, builtin, unknown, ascent;
   struct ShimGlyph *zero;

   if(!system_fonts()) return(0);
   if(!(file = find_font(name, &index, &builtin, &unknown)))
      return(unknown ? -1 : 0);
   if(FT_New_Face(ft_lib, file, index, &f->face))
   {
      f->face = NULL;
      free(file);
      return(0);
   }
   free(file);
   FT_Select_Charmap(f->face, FT_ENCODING_UNICODE);
   f->size = f->face->size;
   if((ascent = size_face(f->face, size)) < 0)
   {
      FT_Done_Face(f->face);
      f->face = NULL;
      return(0);
   }
   if(ascent < 1)    ascent = 1;
   if(ascent > size) ascent = size;
   f->ascent          = ascent;
   f->tf.tf_YSize     = (UWORD)size;
   f->tf.tf_Baseline  = (UWORD)(ascent - 1);
   zero               = glyph_of(f, '0');
   f->tf.tf_XSize     = (UWORD)(zero && zero->advance > 0 ? zero->advance
                                                         : (size + 1) / 2);
   f->tf.tf_Flags     = FPF_DISKFONT;
   if(!FT_IS_FIXED_WIDTH(f->face)) f->tf.tf_Flags |= FPF_PROPORTIONAL;
   if(!FT_IS_SCALABLE(f->face))    f->tf.tf_Flags |= FPF_DESIGNED;
   return(1);
}

static void close_system_font(struct ShimFont *f)
{
   int i;
   if(!f->face) return;
   free_fine_glyphs(f);
   for(i = 0; i < 256; i++)
      if(f->glyph[i])
      {
         free(f->glyph[i]->bits);
         free(f->glyph[i]);
      }
   FT_Done_Face(f->face);
   f->face = NULL;
}

/* Fine text: where the RastPort's bitmap has a fine picture (the screen
 * is shown enlarged), the text is also drawn there from glyphs made at
 * the enlarged size, antialiased, so it is as sharp as the desktop's;
 * the bitmap still gets the Amiga-sized glyphs, for anything that reads
 * it back. Each glyph is placed where its Amiga-sized one is. */
int shim_font_text(struct RastPort *rp, int x, int y, const char *s, int n,
                   int fg, int bg, int mode)
{
   const struct ShimFine *ff;
   struct ShimFont *f;
   int i, r, b, pen = x, fx = 1, fy = 1;

   if(!rp || !(f = shim_font_of(rp->Font)) || !f->face) return(-1);
   if(mode & INVERSVID) { int t = fg; fg = bg; bg = t; }
   ff = (mode & COMPLEMENT) ? NULL : shim_fine_rp(rp);
   if(ff) { fx = ff->fx; fy = ff->fy; }
   for(i = 0; i < n; i++)
   {
      struct ShimGlyph *g = glyph_of(f, (unsigned char)s[i]);
      struct ShimGlyph *G = ff ? fine_glyph_of(f, (unsigned char)s[i],
                                               f->tf.tf_YSize * fy) : NULL;
      if(!g) continue;
      /* JAM2: the character's cell in the background pen first */
      if((mode & JAM2) && !(mode & COMPLEMENT) && g->advance > 0)
         shim_rp_rect(rp, pen, y - f->tf.tf_Baseline, pen + g->advance - 1,
                      y - f->tf.tf_Baseline + f->tf.tf_YSize - 1,
                      SHIM_OP_PEN, bg);
      if(G)
      {
         /* every bitmap pixel either glyph touches, from the fine picture */
         int x0 = pen, x1 = pen + (g->advance > 0 ? g->advance : 1) - 1;
         int y0 = y - f->tf.tf_Baseline;
         int y1 = y0 + f->tf.tf_YSize - 1;
         int X = pen * fx, Y = (y + 1) * fy;
         if(g->h)
         {
            if(pen + g->left < x0)              x0 = pen + g->left;
            if(pen + g->left + g->w - 1 > x1)   x1 = pen + g->left + g->w - 1;
            if(y + 1 - g->top < y0)             y0 = y + 1 - g->top;
            if(y - g->top + g->h > y1)          y1 = y - g->top + g->h;
         }
         if(G->h)
         {
            int gx0 = (X + G->left) / fx - 1, gx1 = (X + G->left + G->w) / fx;
            int gy0 = (Y - G->top) / fy - 1,  gy1 = (Y - G->top + G->h) / fy;
            if(gx0 < x0) x0 = gx0;
            if(gx1 > x1) x1 = gx1;
            if(gy0 < y0) y0 = gy0;
            if(gy1 > y1) y1 = gy1;
         }
         shim_fine_text_box(rp, x0, y0, x1, y1);
         for(r = 0; r < g->h; r++)
            for(b = 0; b < g->w; b++)
               if(g->bits[r * g->w + b])
                  shim_fine_text_pixel(rp, pen + g->left + b,
                                       y + 1 - g->top + r, fg);
         for(r = 0; r < G->h; r++)
            for(b = 0; b < G->w; b++)
               if(G->bits[r * G->w + b])
                  shim_fine_text_cover(rp, X + G->left + b, Y - G->top + r,
                                       fg, G->bits[r * G->w + b]);
      }
      else
         /* Row `top - 1` of the bitmap is the one on the baseline (y) */
         for(r = 0; r < g->h; r++)
            for(b = 0; b < g->w; b++)
               if(g->bits[r * g->w + b])
               {
                  int px = pen + g->left + b, py = y + 1 - g->top + r;
                  if(mode & COMPLEMENT) shim_rp_pixel(rp, px, py, SHIM_OP_XOR, 0);
                  else                  shim_rp_pixel(rp, px, py, SHIM_OP_PEN, fg);
               }
      pen += g->advance;
   }
   return(pen - x);
}

/* The built-in font's fine copy: the desktop's monospace font, one for
 * each cell height used (Intuition's 8, and scaled sizes) */
#define MONO_SIZES 8
static struct ShimFont *mono[MONO_SIZES];
static int              mono_state = 0;   /* 0 untried, 1 ok, -1 none */

static struct ShimFont *mono_font(int ch)
{
   static char *file = NULL;
   static int   index = 0;
   int i;

   if(mono_state < 0) return(NULL);
   if(!mono_state)
   {
      FcPattern *pat;
      mono_state = -1;
      if(!system_fonts() || !(pat = FcNameParse((const FcChar8 *)
                                                "monospace:bold")))
         return(NULL);
      file = match_file(pat, &index);
      FcPatternDestroy(pat);
      if(!file) return(NULL);
      mono_state = 1;
   }
   for(i = 0; i < MONO_SIZES && mono[i]; i++)
      if(mono[i]->tf.tf_YSize == ch) return(mono[i]);
   if(i == MONO_SIZES) return(NULL);
   if(!(mono[i] = calloc(1, sizeof(struct ShimFont)))) return(NULL);
   if(FT_New_Face(ft_lib, file, index, &mono[i]->face))
   {
      free(mono[i]);
      mono[i] = NULL;
      mono_state = -1;
      return(NULL);
   }
   FT_Select_Charmap(mono[i]->face, FT_ENCODING_UNICODE);
   mono[i]->size = mono[i]->face->size;
   mono[i]->tf.tf_YSize = (UWORD)ch;
   return(mono[i]);
}

BOOL shim_fine_cell_text(struct RastPort *rp, int x, int top,
                         const char *s, int n, int fg, int bg, int mode,
                         int cw, int ch)
{
   const struct ShimFine *ff = shim_fine_rp(rp);
   struct ShimFont *f;
   int i, r, b, fx, fy, base;

   if(!ff || (mode & (COMPLEMENT | INVERSVID)) || !(f = mono_font(ch)))
      return(FALSE);
   fx = ff->fx;
   fy = ff->fy;
   for(i = 0; i < n; i++)
   {
      const UBYTE *g = shim_font_glyph((unsigned char)s[i]);
      /* capitals about as tall as the built-in font's 7 rows */
      struct ShimGlyph *G = fine_glyph_of(f, (unsigned char)s[i],
                                          (ch * fy * 5 + 2) / 4);
      int cx = x + i * cw;
      if(!G) return(i > 0);
      /* the baseline as low as lets descenders end in the cell: a line
         below, drawn later, clears its cells; what reaches up into the
         line above, drawn earlier, stays */
      base = ch * fy - f->fdescent;
      if(mode & JAM2)
         shim_rp_rect(rp, cx, top, cx + cw - 1, top + ch - 1, SHIM_OP_PEN,
                      bg);
      shim_fine_text_box(rp, cx, top, cx + cw - 1, top + ch - 1);
      for(r = 0; r < ch; r++)
         for(b = 0; b < cw; b++)
            if((g[r * SHIM_FONT_H / ch] >> (7 - b * SHIM_FONT_W / cw)) & 1)
               shim_fine_text_pixel(rp, cx + b, top + r, fg);
      {
         /* centred across the cell */
         int X = cx * fx + (cw * fx - G->advance) / 2;
         int Y = top * fy + base;
         for(r = 0; r < G->h; r++)
            for(b = 0; b < G->w; b++)
               if(G->bits[r * G->w + b])
                  shim_fine_text_cover(rp, X + G->left + b, Y - G->top + r,
                                       fg, G->bits[r * G->w + b]);
      }
   }
   return(TRUE);
}

int shim_font_length(struct RastPort *rp, const char *s, int n)
{
   struct ShimFont *f;
   int i, w = 0;

   if(!rp || !(f = shim_font_of(rp->Font)) || !f->face) return(-1);
   for(i = 0; i < n; i++)
   {
      struct ShimGlyph *g = glyph_of(f, (unsigned char)s[i]);
      if(g) w += g->advance;
   }
   return(w);
}

/* TextUp() in an installed font: as shim_font_text(), with text-space
 * pixel (u, v) (u along the baseline from the pen, v down from it) at
 * (x + v, y - 1 - u). Returns the length drawn, or -1. */
static int font_text_up(struct RastPort *rp, int x, int y, const char *s,
                        int n, int fg, int mode)
{
   const struct ShimFine *ff;
   struct ShimFont *f;
   int i, r, b, u = 0, fx = 1, fy = 1, len;

   if(!rp || !(f = shim_font_of(rp->Font)) || !f->face) return(-1);
   ff = (mode & COMPLEMENT) ? NULL : shim_fine_rp(rp);
   if(ff) { fx = ff->fx; fy = ff->fy; }
   if(fx != fy) ff = NULL;          /* turned, uneven pixels would warp */
   if((len = shim_font_length(rp, s, n)) < 0) return(-1);
   if(ff)
      shim_fine_text_box(rp, x - f->tf.tf_YSize - 2, y - len - 3,
                         x + f->tf.tf_YSize + 2, y + 2);
   for(i = 0; i < n; i++)
   {
      struct ShimGlyph *g = glyph_of(f, (unsigned char)s[i]);
      struct ShimGlyph *G = ff ? fine_glyph_of(f, (unsigned char)s[i],
                                               f->tf.tf_YSize * fy) : NULL;
      if(!g) continue;
      for(r = 0; r < g->h; r++)
         for(b = 0; b < g->w; b++)
            if(g->bits[r * g->w + b])
            {
               int px = x + 1 - g->top + r, py = y - 1 - (u + g->left + b);
               if(G)                     shim_fine_text_pixel(rp, px, py, fg);
               else if(mode & COMPLEMENT) shim_rp_pixel(rp, px, py,
                                                        SHIM_OP_XOR, 0);
               else                      shim_rp_pixel(rp, px, py,
                                                       SHIM_OP_PEN, fg);
            }
      if(G)
      {
         int X = (x + 1) * fx, Y = y * fy - 1 - u * fy;
         for(r = 0; r < G->h; r++)
            for(b = 0; b < G->w; b++)
               if(G->bits[r * G->w + b])
                  shim_fine_text_cover(rp, X - G->top + r, Y - G->left - b,
                                       fg, G->bits[r * G->w + b]);
      }
      u += g->advance;
   }
   return(u);
}

#else  /* !SHIM_HAVE_SYSTEM_FONTS */

void *shim_psfont_match(const char *psname)
{
   (void)psname;
   return(NULL);
}

BOOL shim_fine_cell_text(struct RastPort *rp, int x, int top,
                         const char *s, int n, int fg, int bg, int mode,
                         int cw, int ch)
{
   (void)rp; (void)x; (void)top; (void)s; (void)n; (void)fg; (void)bg;
   (void)mode; (void)cw; (void)ch;
   return(FALSE);
}

static int open_system_font(struct ShimFont *f, const char *name, int size)
{
   (void)f; (void)name; (void)size;
   return(0);
}
static void close_system_font(struct ShimFont *f) { (void)f; }

int shim_font_text(struct RastPort *rp, int x, int y, const char *s, int n,
                   int fg, int bg, int mode)
{
   (void)rp; (void)x; (void)y; (void)s; (void)n; (void)fg; (void)bg;
   (void)mode;
   return(-1);
}
int shim_font_length(struct RastPort *rp, const char *s, int n)
{
   (void)rp; (void)s; (void)n;
   return(-1);
}
static int font_text_up(struct RastPort *rp, int x, int y, const char *s,
                        int n, int fg, int mode)
{
   (void)rp; (void)x; (void)y; (void)s; (void)n; (void)fg; (void)mode;
   return(-1);
}
#endif /* SHIM_HAVE_SYSTEM_FONTS */

/* Text() turned to read up the window (amiga_host.h). The built-in
 * font's glyphs, scaled to the RastPort's size, go into the bitmap
 * only. */
LONG TextUp(struct RastPort *rp, CONST_STRPTR string, ULONG count)
{
   int n = (int)count, x, y, ch, cw, base, i, r, b, w;
   const char *s = (const char *)string;

   if(!rp || !s) return(0);
   x = rp->cp_x;
   y = rp->cp_y;
   w = font_text_up(rp, x, y, s, n, (UBYTE)rp->FgPen, rp->DrawMode);
   if(w < 0)
   {
      ch   = rp->TxHeight ? rp->TxHeight : SHIM_FONT_H;
      cw   = rp->TxWidth  ? rp->TxWidth  : SHIM_FONT_W;
      base = rp->TxHeight ? rp->TxBaseline : SHIM_FONT_BASELINE;
      for(i = 0; i < n; i++)
      {
         const UBYTE *g = shim_font_glyph((unsigned char)s[i]);
         for(r = 0; r < ch; r++)
            for(b = 0; b < cw; b++)
               if((g[r * SHIM_FONT_H / ch] >> (7 - b * SHIM_FONT_W / cw)) & 1)
                  shim_rp_pixel(rp, x - base + r, y - 1 - (i * cw + b),
                                (rp->DrawMode & COMPLEMENT) ? SHIM_OP_XOR
                                                            : SHIM_OP_PEN,
                                (UBYTE)rp->FgPen);
      }
      w = n * cw;
   }
   rp->cp_y = (WORD)(y - w);
   return(0);
}

/* ================================================================ */
/* graphics.library and diskfont.library                             */
/* ================================================================ */
struct TextFont *OpenFont(struct TextAttr *textAttr)
{
   struct ShimFont *f;
   struct TextFont *tf;
   const char *name = textAttr && textAttr->ta_Name ?
                      (const char *)textAttr->ta_Name : SHIM_FONT_NAME;
   int size = textAttr ? textAttr->ta_YSize : 0;

   /* 0 (or nonsense) means the default size */
   if(size <= 0)            size = SHIM_FONT_H;
   if(size > SHIM_FONT_MAX) size = SHIM_FONT_MAX;

   if(!(f = calloc(1, sizeof(*f)))) return(NULL);
   tf = &f->tf;
   if(!(tf->tf_Message.mn_Node.ln_Name = strdup(name)))
   {
      free(f);
      return(NULL);
   }
   tf->tf_Message.mn_Node.ln_Type = NT_FONT;
   tf->tf_Message.mn_Length = sizeof(*tf);
   tf->tf_Style     = FS_NORMAL;
   tf->tf_BoldSmear = 1;
   tf->tf_Accessors = 1;
   tf->tf_LoChar    = 0;
   tf->tf_HiChar    = 255;
   switch(open_system_font(f, name, size))
   {
   case 1:
      break;
   case -1:                             /* no such font */
      free(tf->tf_Message.mn_Node.ln_Name);
      free(f);
      return(NULL);
   default:
      /* The built-in font, scaled */
      tf->tf_YSize    = (UWORD)size;
      tf->tf_XSize    = (UWORD)((size * SHIM_FONT_W + SHIM_FONT_H / 2) /
                                SHIM_FONT_H);
      tf->tf_Baseline = (UWORD)shim_font_baseline(size);
      tf->tf_Flags    = FPF_ROMFONT;
      if(size == SHIM_FONT_H) tf->tf_Flags |= FPF_DESIGNED;
      break;
   }
   f->next = fonts;
   fonts   = f;
   return(tf);
}

struct TextFont *OpenDiskFont(struct TextAttr *textAttr)
{
   return(OpenFont(textAttr));
}

void CloseFont(struct TextFont *textFont)
{
   struct ShimFont *f, **fp;

   if(!textFont) return;
   if(textFont->tf_Accessors > 1) { textFont->tf_Accessors--; return; }
   for(fp = &fonts; (f = *fp) != NULL; fp = &f->next)
      if(&f->tf == textFont)
      {
         *fp = f->next;
         close_system_font(f);
         free(textFont->tf_Message.mn_Node.ln_Name);
         free(f);
         return;
      }
}

/* The RastPort takes the font's size, which Text() draws in */
LONG SetFont(struct RastPort *rp, struct TextFont *textFont)
{
   if(!rp || !textFont) return(0);
   rp->Font       = textFont;
   rp->TxHeight   = textFont->tf_YSize;
   rp->TxWidth    = textFont->tf_XSize;
   rp->TxBaseline = textFont->tf_Baseline;
   return(1);
}

/* The buffer: a struct AvailFontsHeader, the entries right after it (at
 * &afh[1], where callers look, so not necessarily aligned: written with
 * memcpy), then the names. Returns how many bytes short the buffer is,
 * or 0. */
LONG AvailFonts(STRPTR buffer, LONG bufBytes, LONG flags)
{
   struct AvailFontsHeader afh;
   struct AvailFonts       af;
   size_t entries = sizeof(afh) + sizeof(af);
   size_t need    = entries + sizeof(SHIM_FONT_NAME);
   UBYTE *buf     = (UBYTE *)buffer;

   if(!(flags & AFF_MEMORY))
   {
      /* Only the "ROM" font exists, and it is in memory */
      if(buffer && bufBytes >= (LONG)sizeof(afh))
      {
         afh.afh_NumEntries = 0;
         memcpy(buf, &afh, sizeof(afh));
         return(0);
      }
      return((LONG)sizeof(afh) - (bufBytes > 0 ? bufBytes : 0));
   }
   if(!buffer || bufBytes < (LONG)need)
      return((LONG)need - (bufBytes > 0 ? bufBytes : 0));

   memcpy(buf + entries, SHIM_FONT_NAME, sizeof(SHIM_FONT_NAME));
   afh.afh_NumEntries   = 1;
   memset(&af, 0, sizeof(af));
   af.af_Type           = AFF_MEMORY;
   af.af_Attr.ta_Name   = (STRPTR)(buf + entries);
   af.af_Attr.ta_YSize  = SHIM_FONT_H;
   af.af_Attr.ta_Style  = FS_NORMAL;
   af.af_Attr.ta_Flags  = FPF_ROMFONT | FPF_DESIGNED;
   memcpy(buf, &afh, sizeof(afh));
   memcpy(buf + sizeof(afh), &af, sizeof(af));
   return(0);
}
