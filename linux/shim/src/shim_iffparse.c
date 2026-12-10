/* iffparse.library: writing IFF files to a DOS stream.
 *
 * Covers what writers use: AllocIFF, InitIFFasDOS, OpenIFF(IFFF_WRITE),
 * PushChunk, WriteChunkBytes, WriteChunkRecords, PopChunk, CloseIFF,
 * FreeIFF, plus GoodID, GoodType and IDtoStr. Reading (OpenIFF with
 * IFFF_READ, ParseIFF and the property calls) is not provided: OpenIFF
 * refuses it with IFFERR_NOHOOK.
 *
 * As on the Amiga, chunk headers (IDs, sizes) are written big-endian and
 * odd-sized chunks are padded with a zero byte. A chunk pushed with
 * IFFSIZE_UNKNOWN gets a placeholder size, filled in by PopChunk() by
 * seeking back, so the stream must be seekable (a DOS file). The chunk
 * data is written exactly as the caller gives it.
 */
#include <stdlib.h>
#include <string.h>
#include <proto/dos.h>
#include <proto/iffparse.h>

#define IFF_MAXDEPTH 32

struct ShimIFFContext {
   LONG id, type;
   LONG size;          /* as pushed: IFFSIZE_UNKNOWN or the size        */
   LONG sizepos;       /* stream offset of the size field               */
   LONG count;         /* data bytes written so far (with a FORM type)  */
};

struct ShimIFF {
   struct IFFHandle      iff;      /* first: the handle callers see     */
   int                   dos;      /* InitIFFasDOS() called             */
   int                   open;     /* between OpenIFF() and CloseIFF()  */
   LONG                  pos;      /* our offset in the stream          */
   struct ShimIFFContext ctx[IFF_MAXDEPTH];
};

#define SHIM_IFF(h) ((struct ShimIFF *)(h))

static int is_group(LONG id)
{
   return(id == ID_FORM || id == ID_LIST || id == ID_CAT || id == ID_PROP);
}

static LONG put(struct ShimIFF *si, const void *buf, LONG n)
{
   if(n <= 0) return(0);
   if(Write(si->iff.iff_Stream, (CONST_STRPTR)buf, n) != n)
      return(IFFERR_WRITE);
   si->pos += n;
   return(0);
}

static LONG put_be32(struct ShimIFF *si, LONG v)
{
   UBYTE b[4];
   b[0] = (UBYTE)((ULONG)v >> 24); b[1] = (UBYTE)((ULONG)v >> 16);
   b[2] = (UBYTE)((ULONG)v >> 8);  b[3] = (UBYTE)v;
   return(put(si, b, 4));
}

struct IFFHandle *AllocIFF(void)
{
   return((struct IFFHandle *)calloc(1, sizeof(struct ShimIFF)));
}

void FreeIFF(struct IFFHandle *iff)
{
   free(iff);
}

void InitIFFasDOS(struct IFFHandle *iff)
{
   if(!iff) return;
   SHIM_IFF(iff)->dos = 1;
   iff->iff_Flags |= IFFF_FSEEK | IFFF_RSEEK;
}

LONG OpenIFF(struct IFFHandle *iff, LONG rwMode)
{
   struct ShimIFF *si = SHIM_IFF(iff);

   if(!iff || !si->dos || !iff->iff_Stream) return(IFFERR_NOHOOK);
   if((rwMode & IFFF_RWBITS) != IFFF_WRITE) return(IFFERR_NOHOOK);
   iff->iff_Flags = (iff->iff_Flags & ~IFFF_RWBITS) | IFFF_WRITE;
   iff->iff_Depth = 0;
   si->pos  = 0;
   si->open = 1;
   return(0);
}

LONG PushChunk(struct IFFHandle *iff, LONG type, LONG id, LONG size)
{
   struct ShimIFF        *si = SHIM_IFF(iff);
   struct ShimIFFContext *c;
   LONG err;

   if(!iff || !si->open) return(IFFERR_NOSCOPE);
   if(iff->iff_Depth >= IFF_MAXDEPTH) return(IFFERR_NOMEM);
   /* At the top level only a group chunk may start */
   if(iff->iff_Depth == 0 && !is_group(id)) return(IFFERR_NOTIFF);
   /* Inside a chunk that is not a group, nothing may be pushed */
   if(iff->iff_Depth > 0 && !is_group(si->ctx[iff->iff_Depth - 1].id))
      return(IFFERR_SYNTAX);
   if(!is_group(id) && type == 0 && iff->iff_Depth > 0)
      type = si->ctx[iff->iff_Depth - 1].type;

   c = &si->ctx[iff->iff_Depth];
   c->id      = id;
   c->type    = type;
   c->size    = size;
   c->count   = 0;
   if((err = put_be32(si, id))) return(err);
   c->sizepos = si->pos;
   if((err = put_be32(si, size == IFFSIZE_UNKNOWN ? 0 : size))) return(err);
   if(is_group(id))
   {
      if((err = put_be32(si, type))) return(err);
      c->count = 4;
   }
   iff->iff_Depth++;
   return(0);
}

LONG WriteChunkBytes(struct IFFHandle *iff, APTR buf, LONG numBytes)
{
   struct ShimIFF        *si = SHIM_IFF(iff);
   struct ShimIFFContext *c;
   LONG err;

   if(!iff || !si->open || iff->iff_Depth == 0) return(IFFERR_EOC);
   c = &si->ctx[iff->iff_Depth - 1];
   if(numBytes < 0) return(IFFERR_SYNTAX);
   /* A known size may not be overrun */
   if(c->size != IFFSIZE_UNKNOWN && c->count + numBytes > c->size)
      numBytes = c->size - c->count;
   if((err = put(si, buf, numBytes))) return(err);
   c->count += numBytes;
   return(numBytes);
}

LONG WriteChunkRecords(struct IFFHandle *iff, APTR buf, LONG bytesPerRecord,
                       LONG numRecords)
{
   LONG n;
   if(bytesPerRecord <= 0 || numRecords <= 0) return(0);
   n = WriteChunkBytes(iff, buf, bytesPerRecord * numRecords);
   return(n < 0 ? n : n / bytesPerRecord);
}

LONG PopChunk(struct IFFHandle *iff)
{
   struct ShimIFF        *si = SHIM_IFF(iff);
   struct ShimIFFContext *c;
   LONG err, end;
   static const UBYTE pad = 0;

   if(!iff || !si->open || iff->iff_Depth == 0) return(IFFERR_EOF);
   c = &si->ctx[iff->iff_Depth - 1];

   if(c->size == IFFSIZE_UNKNOWN)
   {
      /* Go back and write the size, then return to the end */
      end = si->pos;
      if(Seek(iff->iff_Stream, c->sizepos, OFFSET_BEGINNING) < 0)
         return(IFFERR_SEEK);
      si->pos = c->sizepos;
      if((err = put_be32(si, c->count))) return(err);
      if(Seek(iff->iff_Stream, end, OFFSET_BEGINNING) < 0)
         return(IFFERR_SEEK);
      si->pos = end;
   }
   else if(c->count != c->size)
      return(IFFERR_MANGLED);

   if(c->count & 1)
      if((err = put(si, &pad, 1))) return(err);

   iff->iff_Depth--;
   if(iff->iff_Depth > 0)
      si->ctx[iff->iff_Depth - 1].count += 8 + c->count + (c->count & 1);
   return(0);
}

/* Ends the IFF transaction, closing any chunks still open. The stream
 * itself is the caller's to close. */
void CloseIFF(struct IFFHandle *iff)
{
   if(!iff || !SHIM_IFF(iff)->open) return;
   while(iff->iff_Depth > 0)
      if(PopChunk(iff)) break;
   iff->iff_Depth = 0;
   SHIM_IFF(iff)->open = 0;
}

LONG GoodID(LONG id)
{
   int i;
   UBYTE c;
   /* Printable ASCII, no leading space, no space before a non-space */
   if(((ULONG)id >> 24) == ' ') return(FALSE);
   for(i = 3; i >= 0; i--)
   {
      c = (UBYTE)((ULONG)id >> (8 * i));
      if(c < ' ' || c > '~') return(FALSE);
      if(c == ' ' && i > 0)
      {
         int j;
         for(j = i - 1; j >= 0; j--)
            if((UBYTE)((ULONG)id >> (8 * j)) != ' ') return(FALSE);
         break;
      }
   }
   return(TRUE);
}

LONG GoodType(LONG type)
{
   int i;
   if(!GoodID(type)) return(FALSE);
   for(i = 0; i < 4; i++)
   {
      UBYTE c = (UBYTE)((ULONG)type >> (8 * i));
      if(c >= 'a' && c <= 'z') return(FALSE);
      if(c != ' ' && !(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9'))
         return(FALSE);
   }
   return(TRUE);
}

STRPTR IDtoStr(LONG id, STRPTR buf)
{
   buf[0] = (UBYTE)((ULONG)id >> 24);
   buf[1] = (UBYTE)((ULONG)id >> 16);
   buf[2] = (UBYTE)((ULONG)id >> 8);
   buf[3] = (UBYTE)id;
   buf[4] = 0;
   return(buf);
}
