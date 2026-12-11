POPT = -dDOPROTOS -pr
COPT = -dDEMO_VERSION

OFILES = menus.o main.o requesters.o handlers.o FileIO.o Plots.o commands.o axes.o \
         Fonts.o Plotting.o svdfit.o smooth.o robust.o rexx.o psroutines.o \
         barchart.o piechart.o hpgl.o messages.o dr2d.o iffutil.o svg.o png.o pdf.o
PFILES = menus_protos.h main_protos.h requesters_protos.h handlers_protos.h \
         FileIO_protos.h Plots_protos.h commands_protos.h axes_protos.h \
         fonts_protos.h plotting_protos.h svdfit_protos.h smooth_protos.h \
         robust_protos.h rexx_protos.h barchart_protos.h piechart_protos.h \
         hpgl_protos.h messages_protos.h dr2d_protos.h iffutil_protos.h
IFILES = amplot.h interface.h mylib:myio.h mylib:macros.h

AMPlot : $(OFILES)
   blink with linkfile
   
main.o :          /main.c         $(IFILES) menudefs.h
   lc $(COPT) -omain.o    /main.c

menus.o :         /menus.c        $(IFILES)
   lc $(COPT) -omenus.o    /menus.c

requesters.o :    /requesters.c   $(IFILES)
   lc $(COPT) -orequesters.o    /requesters.c

handlers.o :      /handlers.c     $(IFILES)
   lc $(COPT) -ohandlers.o    /handlers.c

FileIO.o :        /FileIO.c       $(IFILES)
   lc $(COPT) -oFileIO.o    /FileIO.c

Plots.o :         /Plots.c        $(IFILES)
   lc $(COPT) -oPlots.o    /Plots.c

commands.o :      /commands.c     $(IFILES) menudefs.h
   lc $(COPT) -ocommands.o    /commands.c

axes.o :          /axes.c         $(IFILES)
   lc $(COPT) -oaxes.o    /axes.c

Fonts.o :         /Fonts.c        $(IFILES)
   lc $(COPT) -oFonts.o    /Fonts.c

Plotting.o :      /Plotting.c     $(IFILES)
   lc $(COPT) -oPlotting.o    /Plotting.c

svdfit.o :        /svdfit.c
   lc $(COPT) -osvdfit.o    /svdfit.c

smooth.o :        /smooth.c
   lc $(COPT) -osmooth.o    /smooth.c

robust.o :        /robust.c
   lc $(COPT) -orobust.o    /robust.c

rexx.o :          /rexx.c         $(IFILES) menudefs.h
   lc $(COPT) -orexx.o    /rexx.c

psroutines.o :    /psroutines.c   ps.h
   lc $(COPT) -opsroutines.o    /psroutines.c

svg.o :           /svg.c          svg.h
   lc $(COPT) -osvg.o           /svg.c
png.o :           /png.c          png.h
   lc $(COPT) -opng.o           /png.c
pdf.o :           /pdf.c          pdf.h
   lc $(COPT) -opdf.o           /pdf.c

barchart.o :      /barchart.c     $(IFILES)
   lc $(COPT) -obarchart.o    /barchart.c

piechart.o :      /piechart.c     $(IFILES)
   lc $(COPT) -opiechart.o    /piechart.c

hpgl.o :          /hpgl.c         hpgl.h
   lc $(COPT) -ohpgl.o    /hpgl.c

messages.o :      /messages.c
   lc $(COPT) -omessages.o    /messages.c

dr2d.o :          /dr2d.c         dr2d.h
   lc $(COPT) -odr2d.o    /dr2d.c

iffutil.o :       /iffutil.c
   lc $(COPT) -oiffutil.o    /iffutil.c




clean :
   delete *.o





protos : $(PFILES)


main_protos.h :         /main.c
   lc $(POPT) -omain_protos.h       /main
menus_protos.h :        /menus.c
   lc $(POPT) -omenus_protos.h      /menus
requesters_protos.h :   /requesters.c
   lc $(POPT) -orequesters_protos.h /requesters
handlers_protos.h :     /handlers.c
   lc $(POPT) -ohandlers_protos.h   /handlers
FileIO_protos.h :       /FileIO.c
   lc $(POPT) -oFileIO_protos.h     /FileIO
Plots_protos.h :        /Plots.c
   lc $(POPT) -oPlots_protos.h      /Plots
   ;"Correct this one by hand!!!!!!!!!"
commands_protos.h :     /commands.c
   lc $(POPT) -ocommands_protos.h   /commands
axes_protos.h :         /axes.c
   lc $(POPT) -oaxes_protos.h       /axes
fonts_protos.h :        /Fonts.c
   lc $(POPT) -ofonts_protos.h      /Fonts
plotting_protos.h :     /plotting.c
   lc $(POPT) -oplotting_protos.h   /Plotting
svdfit_protos.h :       /svdfit.c
   lc $(POPT) -osvdfit_protos.h     /svdfit
   ;"Correct this one by hand!!!!!!!!!"
smooth_protos.h :       /smooth.c
   lc $(POPT) -osmooth_protos.h     /smooth
robust_protos.h :       /robust.c
   lc $(POPT) -orobust_protos.h     /robust
rexx_protos.h :         /rexx.c
   lc $(POPT) -orexx_protos.h       /rexx
barchart_protos.h :     /barchart.c
   lc $(POPT) -obarchart_protos.h   /barchart
piechart_protos.h :     /piechart.c
   lc $(POPT) -opiechart_protos.h   /piechart
hpgl_protos.h :         /hpgl.c
   lc $(POPT) -ohpgl_protos.h       /hpgl
messages_protos.h :     /messages.c
   lc $(POPT) -omessages_protos.h   /messages
dr2d_protos.h :         /dr2d.c
   lc $(POPT) -odr2d_protos.h       /dr2d
iffutil_protos.h :      /iffutil.c
   lc $(POPT) -oiffutil_protos.h    /iffutil

