# Compile flags
COPT = math=s precision=double ignore=217 

# Files for maths
MFILES = indexf.o smooth.o svdfit.o robust.o generalmaths.o

# Files for biop
BFILES = angle.o fit.o indexpdb.o readpdb.o writepdb.o readcssr.o \
writecssr.o ReadPIR.o 

# Files for general
GFILES = pad.o general.o array.o chresize.o csclip.o parse.o 

# Files for plotting
PFILES = hpgl.o psroutines.o 

# Files for AmigaSupp (None of these uses maths routines)
AFILES = Make3D.o OnBoolGadget.o saferectfill.o \
messages.o Border3D.o clearwindow.o DBuff.o myio.o \
handlemenu.o font.o pointer.o disptype.o gadgmenu.o GetAFile.o \
STSAutoRequest.o text.o WaitForReq.o clipdraw.o movewords.o


#
#  Key for building all libraries
#
all : maths.lib biop.lib general.lib plotting.lib amigasupp.lib



#
#  Build each library
#
maths.lib : $(MFILES)
   oml maths.lib r $(MFILES)

biop.lib : $(BFILES)
   oml biop.lib r $(BFILES)

general.lib : $(GFILES)
   oml general.lib r $(GFILES)

plotting.lib : $(PFILES)
   oml plotting.lib r $(PFILES)

amigasupp.lib : $(AFILES)
   oml amigasupp.lib r $(AFILES) 


#
#  Build objects from source
#
.c.o:
   sc $(COPT) $*

clipdraw.o : clipdraw.a
   asm -m3 -iInclude: clipdraw.a

movewords.o : movewords.a
   asm -m3 -iInclude: movewords.a


