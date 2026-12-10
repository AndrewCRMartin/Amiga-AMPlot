/* This ARexx script asks AMPlot2 to plot a PostScript file then
   sends processes it with the PixelScript PostScript interpreter.
   The script assumes that PixelScript is in the directory work:pxs
*/

/* Send commands to AMPlot2 */
address "AMPlot.1"

/* Ask AMPlot2 to do a PostScript plot */
psplot "ram:temp.ps"
endplot

/* Get PixelScript to process the file */
address "COMMAND" "run >nil: <nil: work:pxs/pxs ram:temp.ps"

/* These are alternative printing options.
*/
/* Send the file to a PostScript printer on the serial port    */
/* address "COMMAND" "copy ram:temp.ps SER:"                   */
/* Send the file to a PostScript printer on the parallel port  */
/* address "COMMAND" "copy ram:temp.ps PAR:"                   */
/* Send the file to the SaxonScript interpreter device         */
/* address "COMMAND" "copy ram:temp.ps PSC:"                   */
