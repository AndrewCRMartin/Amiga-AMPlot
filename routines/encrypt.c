/*************************************************************************

   Program:    
   File:       encrypt.c
   
   Version:    V1.0
   Date:       18.03.92
   Function:   Uni-directional encryption scheme for passwords, etc.
   
   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
**************************************************************************

   This program is not in the public domain, but it may be freely copied
   and distributed for no charge providing this header is included.
   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified. If someone
   else breaks this code, I don't want to be blamed for code that does not
   work! The code may not be sold commercially without prior permission
   from the author, although it may be given away free with commercial 
   products, providing it is made clear that this program is free and that
   the source code is provided with the program.

**************************************************************************

   Description:
   ============
   Encrypts a string for password protection, etc. The encryption is 
   uni-directional. i.e. there is no guarantee that you can get back from
   the encrypted version to the original string.

   Takes the following steps:

   1. Shift all bits left
   2. Flip all bits
   3. Reverse bit pattern
   4. Roll left by a number of times depending on position in string,
   5. Check at least one bit is set and roll left enough times to ensure
      a printable character will result when the most significant bit is 
      masked out
   6. Mask out the most significant bit

**************************************************************************

   Usage:
   ======
   char *encrypt(char *string)

   Returns a pointer to the encrypted string. String length must be less
   than 80 characters; returns a NULL pointer if this is not so.

**************************************************************************

   Revision History:
   =================

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>

/************************************************************************/
/* Defines
*/
#define MAXSTRING 80

/************************************************************************/
/* Prototypes
*/
char *encrypt(char *string);

static unsigned char ReverseBits(unsigned char ch);
static unsigned char RollL(unsigned char ch, int nroll);


/************************************************************************/
/*>char *encrypt(char *string)
   ---------------------------
   Encrypts a string of up to MAXSTRING characters.
   Input:   A string to be encrypted
   Returns: A pointer to the encrypted string
   18.02.92 Original    By: ACRM
*/
char *encrypt(char *string)
{
   static   char  crypt[MAXSTRING];
   unsigned char  ch;
   unsigned int   i,
                  len;

   if((len = strlen(string)) > MAXSTRING) return((char *)NULL);


   for(i=0; i<len; i++)
   {
      ch = string[i];

      /* Shift all bits left                                            */
      ch = ch << 1;

      /* Flip all bits                                                  */
      ch ^= 0xFF;

      /* Reverse the bit pattern                                        */
      ch = ReverseBits(ch);

      /* Roll left a number of times depending on the position in the 
         string
      */
      ch = RollL(ch,i);

      /* Use only normal printable characters by masking out the top bit
         and rolling left if the value is below 0x20 (a space). First 
         check that at least one bit is set!
      */
      if((ch & 0x7F) == 0x00) ch |= 0x01;

      while((ch & 0x7F) < 0x20)
      {
         ch = RollL(ch, 1);
      }

      /* Set the highest bit low                                        */
      ch &= 0x7F;

      crypt[i] = ch;
   }
   crypt[i] = '\0';

   return(crypt);
}

/************************************************************************/
/*>static unsigned char ReverseBits(unsigned char ch)
   --------------------------------------------------
   Reverse the bits in a byte
   Input:   Byte to modify
   Returns: Modified byte
   18.03.92 Original    By: ACRM
*/
static unsigned char ReverseBits(unsigned char ch)
{
   unsigned int   i;
   unsigned char  ch2 = '\0',
                  inbit,
                  outbit;

   for(i=0; i<8; i++)
   {
      inbit  = 0x01 << i;           /* Select the bits of interest      */
      outbit = 0x80 >> i;
      
      if(ch & inbit) ch2 |= outbit;
      else           ch2 &= ~outbit;
   }   

   return(ch2);
}

/************************************************************************/
/*>static unsigned char RollL(unsigned char ch, int nroll)
   -------------------------------------------------------
   Roll the bits in a byte to the left with wrap around
   Input:   Byte to modify, number of roll steps
   Returns: Modified byte
   18.03.92 Original    By: ACRM
*/
static unsigned char RollL(unsigned char ch, int nroll)
{
   unsigned char  TopBit;
   int            i;

   for(i=0; i<nroll; i++)
   {
      if(ch & 0x80)  TopBit = 0x01;
      else           TopBit = 0x00;
      ch = ch << 1;
      ch |= TopBit;
   }

   return(ch);
}

/************************************************************************/
/*                                                                      */
/*                            DEMO CODE                                 */
/*                                                                      */
/************************************************************************/
#ifdef DEMO
int main(void)
{
   char string[24];
   char *enc;

   while(strcmp(string,"end"))
   {
      scanf("%s",string);
      enc = encrypt(string);
      if(enc) printf("String: `%s'; Encoded: `%s'\n",string,enc);
   }
}
#endif