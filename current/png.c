/****************************************************************************

   Program:    AMPlot2
   File:       png.c

   Version:    V1.0
   Date:       11.12.26
   Function:   PNG (Portable Network Graphics) writer

   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin

*****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

*****************************************************************************

   Description:
   ============
   Writes an area of a planar BitMap (the pens of an Amiga drawing) as a
   PNG file with a palette: one byte a pixel, the pen number, and the
   pens' colours in the PLTE chunk.

   Nothing outside the program is needed: the pixels are compressed
   here, with deflate's fixed Huffman codes and LZ77 matches found
   through a hash of three bytes. That is not as small as zlib can make
   them, but plots, mostly runs of the background, still compress well.

   The BitMap is read directly: bit (0x80 >> (x & 7)) of byte
   (y * BytesPerRow + x / 8) of each plane, plane 0 the lowest bit of
   the pen.

*****************************************************************************

   Usage:
   ======
   PNGContentBounds() finds the area that has been drawn in;
   PNGWriteBitMap() writes an area to an open AmigaDOS file.

*****************************************************************************

   Revision History:
   =================
   11.12.26 Original

****************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/types.h>
#include <dos/dos.h>
#include <proto/dos.h>
#include "png.h"

/***************************************************************************/
/* Defines
*/
#define PNG_IDATSIZE 32768L   /* Compressed bytes per IDAT chunk           */
#define PNG_WSIZE    32768L   /* deflate's window                          */
#define PNG_WMASK    (PNG_WSIZE-1)
#define PNG_HSIZE    4096     /* Hash table entries                        */
#define PNG_MAXCHAIN 32       /* Earlier matches looked at                 */
#define PNG_MINMATCH 3
#define PNG_MAXMATCH 258

/***************************************************************************/
/* Statics
*/
static struct FileHandle *PNGFile = NULL;
static unsigned long PNGCRCTable[256];
static int           PNGCRCReady  = 0;
static UBYTE         *PNGOut      = NULL;   /* IDAT data being collected   */
static long          PNGOutLen    = 0;
static unsigned long PNGBitBuf    = 0;      /* Bits waiting to be written  */
static int           PNGBitCnt    = 0;
static int           PNGError     = 0;      /* A write failed              */

/* deflate's lengths and distances: the first of each code's range and
   its number of extra bits
*/
static int LenBase[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,
                          35,43,51,59,67,83,99,115,131,163,195,227,258};
static int LenExtra[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,
                           3,3,3,3,4,4,4,4,5,5,5,5,0};
static long DistBase[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,
                            257,385,513,769,1025,1537,2049,3073,4097,
                            6145,8193,12289,16385,24577};
static int DistExtra[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,
                            7,7,8,8,9,9,10,10,11,11,12,12,13,13};

/***************************************************************************/
/* Prototypes of static functions
*/
static int           Pixel(struct BitMap *bm, int x, int y);
static void          MakeCRCTable(void);
static unsigned long CRC(unsigned long crc, UBYTE *buf, long len);
static void          PutULong(UBYTE *buf, unsigned long val);
static void          WriteBytes(UBYTE *buf, long len);
static void          WriteChunk(char *type, UBYTE *data, long len);
static void          FlushIDAT(void);
static void          OutByte(int c);
static void          PutBits(unsigned long val, int n);
static void          PutHuff(int code, int len);
static void          Literal(int c);
static void          Match(int len, long dist);
static int           Deflate(UBYTE *data, long n);

/***************************************************************************/
/*>static int Pixel(struct BitMap *bm, int x, int y)
   -------------------------------------------------
   The pen at (x,y) in a BitMap.
   11.12.26 Original
*/
static int Pixel(struct BitMap *bm,
                 int           x,
                 int           y)
{
   long  off = (long)y * bm->BytesPerRow + (x >> 3);
   UBYTE bit = (UBYTE)(0x80 >> (x & 7));
   int   p,
         pen  = 0;

   for(p=0; p<bm->Depth; p++)
   {
      if(bm->Planes[p][off] & bit) pen |= (1 << p);
   }
   return(pen);
}

/***************************************************************************/
/*>int PNGContentBounds(struct BitMap *bm, int width, int height,
                        int background, int *xmin, int *ymin,
                        int *xmax, int *ymax)
   ---------------------------------------------------------------
   Finds the smallest rectangle holding every pixel of the first width by
   height pixels of the BitMap that is not the background pen. Returns
   0 if there are none (the rectangle is then the whole area), else 1.
   11.12.26 Original
*/
int PNGContentBounds(struct BitMap *bm,
                     int           width,
                     int           height,
                     int           background,
                     int           *xmin,
                     int           *ymin,
                     int           *xmax,
                     int           *ymax)
{
   int x, y,
       found = 0;

   *xmin = width;
   *ymin = height;
   *xmax = -1;
   *ymax = -1;

   for(y=0; y<height; y++)
   {
      for(x=0; x<width; x++)
      {
         if(Pixel(bm, x, y) != background)
         {
            if(x < *xmin) *xmin = x;
            if(x > *xmax) *xmax = x;
            if(y < *ymin) *ymin = y;
            *ymax = y;
            found = 1;
         }
      }
   }

   if(!found)
   {
      *xmin = 0;
      *ymin = 0;
      *xmax = width  - 1;
      *ymax = height - 1;
   }
   return(found);
}

/***************************************************************************/
/*>static void MakeCRCTable(void)
   ------------------------------
   The table for PNG's CRC (that of ISO 3309 and zlib).
   11.12.26 Original
*/
static void MakeCRCTable(void)
{
   unsigned long c;
   int           n, k;

   for(n=0; n<256; n++)
   {
      c = (unsigned long)n;
      for(k=0; k<8; k++)
      {
         if(c & 1) c = 0xEDB88320UL ^ (c >> 1);
         else      c = c >> 1;
      }
      PNGCRCTable[n] = c & 0xFFFFFFFFUL;
   }
   PNGCRCReady = 1;
}

/***************************************************************************/
/*>static unsigned long CRC(unsigned long crc, UBYTE *buf, long len)
   -----------------------------------------------------------------
   Updates a running CRC (start with 0xFFFFFFFF; the CRC is the result
   inverted).
   11.12.26 Original
*/
static unsigned long CRC(unsigned long crc,
                         UBYTE         *buf,
                         long          len)
{
   long i;

   if(!PNGCRCReady) MakeCRCTable();
   for(i=0; i<len; i++)
      crc = PNGCRCTable[(crc ^ buf[i]) & 0xFF] ^ (crc >> 8);
   return(crc & 0xFFFFFFFFUL);
}

/***************************************************************************/
/*>static void PutULong(UBYTE *buf, unsigned long val)
   ---------------------------------------------------
   Four bytes, most significant first, as PNG has them.
   11.12.26 Original
*/
static void PutULong(UBYTE         *buf,
                     unsigned long val)
{
   buf[0] = (UBYTE)((val >> 24) & 0xFF);
   buf[1] = (UBYTE)((val >> 16) & 0xFF);
   buf[2] = (UBYTE)((val >>  8) & 0xFF);
   buf[3] = (UBYTE)( val        & 0xFF);
}

/***************************************************************************/
/*>static void WriteBytes(UBYTE *buf, long len)
   --------------------------------------------
   11.12.26 Original
*/
static void WriteBytes(UBYTE *buf,
                       long  len)
{
   if(PNGError || len <= 0) return;
   if(Write((BPTR)PNGFile, (APTR)buf, len) != len) PNGError = 1;
}

/***************************************************************************/
/*>static void WriteChunk(char *type, UBYTE *data, long len)
   ---------------------------------------------------------
   A chunk: its length, type, data and CRC.
   11.12.26 Original
*/
static void WriteChunk(char  *type,
                       UBYTE *data,
                       long  len)
{
   UBYTE         buf[4];
   unsigned long crc;

   PutULong(buf, (unsigned long)len);
   WriteBytes(buf, 4L);
   WriteBytes((UBYTE *)type, 4L);
   WriteBytes(data, len);

   crc = CRC(0xFFFFFFFFUL, (UBYTE *)type, 4L);
   crc = CRC(crc, data, len);
   PutULong(buf, crc ^ 0xFFFFFFFFUL);
   WriteBytes(buf, 4L);
}

/***************************************************************************/
/*>static void FlushIDAT(void)
   ---------------------------
   Writes the compressed data collected so far as an IDAT chunk.
   11.12.26 Original
*/
static void FlushIDAT(void)
{
   if(PNGOutLen)
   {
      WriteChunk("IDAT", PNGOut, PNGOutLen);
      PNGOutLen = 0;
   }
}

/***************************************************************************/
/*>static void OutByte(int c)
   --------------------------
   11.12.26 Original
*/
static void OutByte(int c)
{
   PNGOut[PNGOutLen++] = (UBYTE)c;
   if(PNGOutLen == PNG_IDATSIZE) FlushIDAT();
}

/***************************************************************************/
/*>static void PutBits(unsigned long val, int n)
   ---------------------------------------------
   n bits (at most 16) of a deflate stream, least significant first.
   11.12.26 Original
*/
static void PutBits(unsigned long val,
                    int           n)
{
   PNGBitBuf |= (val << PNGBitCnt);
   PNGBitCnt += n;
   while(PNGBitCnt >= 8)
   {
      OutByte((int)(PNGBitBuf & 0xFF));
      PNGBitBuf >>= 8;
      PNGBitCnt  -= 8;
   }
}

/***************************************************************************/
/*>static void PutHuff(int code, int len)
   --------------------------------------
   A Huffman code: these are written most significant bit first.
   11.12.26 Original
*/
static void PutHuff(int code,
                    int len)
{
   unsigned long rev = 0;
   int           i;

   for(i=0; i<len; i++)
   {
      rev = (rev << 1) | (unsigned long)(code & 1);
      code >>= 1;
   }
   PutBits(rev, len);
}

/***************************************************************************/
/*>static void Literal(int c)
   --------------------------
   A literal byte in deflate's fixed codes.
   11.12.26 Original
*/
static void Literal(int c)
{
   if(c < 144) PutHuff(0x30  + c,       8);
   else        PutHuff(0x190 + c - 144, 9);
}

/***************************************************************************/
/*>static void Match(int len, long dist)
   -------------------------------------
   A copy of len bytes from dist bytes back, in deflate's fixed codes.
   11.12.26 Original
*/
static void Match(int  len,
                  long dist)
{
   int i, sym;

   for(i=28; i>0 && LenBase[i] > len; i--) ;
   sym = 257 + i;
   if(sym < 280) PutHuff(sym - 256, 7);
   else          PutHuff(0xC0 + sym - 280, 8);
   if(LenExtra[i]) PutBits((unsigned long)(len - LenBase[i]), LenExtra[i]);

   for(i=29; i>0 && DistBase[i] > dist; i--) ;
   PutHuff(i, 5);
   if(DistExtra[i]) PutBits((unsigned long)(dist - DistBase[i]), DistExtra[i]);
}

/***************************************************************************/
/*>static int Deflate(UBYTE *data, long n)
   ---------------------------------------
   Compresses n bytes as a zlib stream (one deflate block with the fixed
   codes) into the IDAT chunks. Returns 0, or 1 if out of memory.
   11.12.26 Original
*/
static int Deflate(UBYTE *data,
                   long  n)
{
   long          *head,
                 *prev,
                 pos,
                 cand,
                 next,
                 bestdist,
                 i;
   int           bestlen,
                 len,
                 maxlen,
                 chain,
                 h;
   unsigned long s1 = 1,
                 s2 = 0;
   UBYTE         buf[4];

   head = (long *)malloc(PNG_HSIZE * sizeof(long));
   prev = (long *)malloc(PNG_WSIZE * sizeof(long));
   if(head == NULL || prev == NULL)
   {
      if(head) free(head);
      if(prev) free(prev);
      return(1);
   }
   for(i=0; i<PNG_HSIZE; i++) head[i] = -1;

   /* zlib header: deflate, 32K window, no dictionary                     */
   OutByte(0x78);
   OutByte(0x01);

   /* One block, the last, with the fixed codes                           */
   PutBits(1UL, 1);
   PutBits(1UL, 2);

#define HASH(p) ((((int)data[p] << 7) ^ ((int)data[(p)+1] << 4) ^ \
                  (int)data[(p)+2]) & (PNG_HSIZE-1))

   pos = 0;
   while(pos < n)
   {
      bestlen  = 0;
      bestdist = 0;

      if(pos + PNG_MINMATCH <= n)
      {
         maxlen = (n - pos > PNG_MAXMATCH) ? PNG_MAXMATCH : (int)(n - pos);
         h      = HASH(pos);
         cand   = head[h];
         chain  = 0;

         while(cand >= 0 && pos - cand <= PNG_WSIZE &&
               chain++ < PNG_MAXCHAIN)
         {
            if(data[cand + bestlen] == data[pos + bestlen])
            {
               for(len=0; len<maxlen && data[cand+len]==data[pos+len]; len++) ;
               if(len > bestlen)
               {
                  bestlen  = len;
                  bestdist = pos - cand;
                  if(len == maxlen) break;
               }
            }
            next = prev[cand & PNG_WMASK];
            if(next >= cand) break;    /* Slot reused by a later position */
            cand = next;
         }

         prev[pos & PNG_WMASK] = head[h];
         head[h]               = pos;
      }

      if(bestlen >= PNG_MINMATCH)
      {
         Match(bestlen, bestdist);

         /* The positions inside the match are found later too            */
         for(i=pos+1; i<pos+bestlen; i++)
         {
            if(i + PNG_MINMATCH <= n)
            {
               h = HASH(i);
               prev[i & PNG_WMASK] = head[h];
               head[h]             = i;
            }
         }
         pos += bestlen;
      }
      else
      {
         Literal((int)data[pos]);
         pos++;
      }
   }
#undef HASH

   /* End of block, then the rest of the last byte                        */
   PutHuff(0, 7);
   if(PNGBitCnt) PutBits(0UL, 8 - PNGBitCnt);

   /* Adler-32 of the data                                                */
   for(i=0; i<n; i++)
   {
      s1 = (s1 + data[i]) % 65521UL;
      s2 = (s2 + s1)      % 65521UL;
   }
   PutULong(buf, (s2 << 16) | s1);
   for(i=0; i<4; i++) OutByte(buf[i]);

   free(head);
   free(prev);
   return(0);
}

/***************************************************************************/
/*>int PNGWriteBitMap(struct FileHandle *fh, struct BitMap *bm,
                      int x0, int y0, int width, int height,
                      UBYTE *rgb, int ncolours, int dpi)
   ------------------------------------------------------------
   Writes the width by height pixels from (x0,y0) of a BitMap as a PNG
   file with a palette. rgb holds the red, green and blue (0-255) of
   each of the ncolours pens (at most 256; every pen in the BitMap must
   have one); dpi is recorded as the image's resolution. Returns PNG_OK,
   PNG_NOMEM or PNG_WRITEERR.
   11.12.26 Original
*/
int PNGWriteBitMap(struct FileHandle *fh,
                   struct BitMap     *bm,
                   int               x0,
                   int               y0,
                   int               width,
                   int               height,
                   UBYTE             *rgb,
                   int               ncolours,
                   int               dpi)
{
   static UBYTE  sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
   static char   text[] = "Software\0AMPlot2. SciTech Software, 1992";
   UBYTE         hdr[13],
                 phys[9],
                 *raw,
                 *r;
   long          rawlen;
   unsigned long ppm;
   int           x, y,
                 ret = PNG_OK;

   PNGFile   = fh;
   PNGError  = 0;
   PNGOutLen = 0;
   PNGBitBuf = 0;
   PNGBitCnt = 0;

   /* The pixels, each row after a filter byte of 0 (none)                */
   rawlen = (long)(width + 1) * height;
   if((raw = (UBYTE *)malloc(rawlen)) == NULL)
      return(PNG_NOMEM);
   if((PNGOut = (UBYTE *)malloc(PNG_IDATSIZE)) == NULL)
   {
      free(raw);
      return(PNG_NOMEM);
   }
   r = raw;
   for(y=0; y<height; y++)
   {
      *(r++) = 0;
      for(x=0; x<width; x++)
         *(r++) = (UBYTE)Pixel(bm, x0+x, y0+y);
   }

   WriteBytes(sig, 8L);

   PutULong(hdr,   (unsigned long)width);
   PutULong(hdr+4, (unsigned long)height);
   hdr[8]  = 8;                        /* Bits a pixel                     */
   hdr[9]  = 3;                        /* Palette                          */
   hdr[10] = 0;                        /* deflate                          */
   hdr[11] = 0;                        /* Standard filters                 */
   hdr[12] = 0;                        /* Not interlaced                   */
   WriteChunk("IHDR", hdr, 13L);

   WriteChunk("PLTE", rgb, 3L * ncolours);

   ppm = (unsigned long)(dpi / 0.0254 + 0.5);
   PutULong(phys,   ppm);
   PutULong(phys+4, ppm);
   phys[8] = 1;                        /* Metres                           */
   WriteChunk("pHYs", phys, 9L);

   WriteChunk("tEXt", (UBYTE *)text, (long)(sizeof(text) - 1));

   if(Deflate(raw, rawlen))
   {
      ret = PNG_NOMEM;
   }
   else
   {
      FlushIDAT();
      WriteChunk("IEND", NULL, 0L);
   }

   free(raw);
   free(PNGOut);
   PNGOut = NULL;

   if(ret == PNG_OK && PNGError) ret = PNG_WRITEERR;
   return(ret);
}
