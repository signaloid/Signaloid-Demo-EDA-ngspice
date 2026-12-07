# config.mk — SCCE build configuration for ngspice + UxHw integration
#
# Lists all source files needed to compile the full ngspice engine alongside
# the UxHw benchmarking application on the Signaloid Cloud Compute Engine.
#
# SOURCE PATHS MUST NOT ESCAPE THIS DIRECTORY. Makefile.pro emits each object
# as `$(BUILD_DIR)/<source path>.ll`, so a source named `../x/y.c` puts its IR
# at `$(BUILD_DIR)/../x/y.c.ll`, which is OUTSIDE the build directory and so
# survives `make clean`. A later build then silently relinks that stale IR even
# though its compiler flags have changed, which is how a tracing build compiled
# with `-O0 -gdwarf-4` ends up carrying the timing build's `-O2` objects. The
# trees above `src/` are therefore reached through the symlinks beside this
# file, which keeps every emitted path inside `$(BUILD_DIR)`.

# Application sources
SOURCES = \
	main.c \
	utilities.c \
	kernel.c \
	ngspice-sweep-uxhw.c \
	ngspice-sweep-monte-carlo.c \
	common.c

# Modified ngspice files (UxHw integration)
SOURCES += \
	uxhw-modifications/hicumL2_stubs.c \
	uxhw-modifications/posix_stubs.c

# Bison-generated files (committed from native build)
SOURCES += \
	scce-generated/frontend/parse-bison.c \
	scce-generated/spicelib/parser/inpptree-parser.c

# ngspice top-level library sources (sharedspice API)
SOURCES += \
	ngspice-sources/ngspice/src/conf.c \
	ngspice-sources/ngspice/src/ngspice.c \
	uxhw-modifications/sharedspice.c

# KLU complex arithmetic wrappers (same source as real, compiled with -DCOMPLEX)
SOURCES += \
	scce-klu-complex/klu_complex.c \
	scce-klu-complex/klu_diagnostics_complex.c \
	scce-klu-complex/klu_dump_complex.c \
	scce-klu-complex/klu_extract_complex.c \
	scce-klu-complex/klu_factor_complex.c \
	scce-klu-complex/klu_free_numeric_complex.c \
	scce-klu-complex/klu_kernel_complex.c \
	scce-klu-complex/klu_multiply_complex.c \
	scce-klu-complex/klu_refactor_complex.c \
	scce-klu-complex/klu_scale_complex.c \
	scce-klu-complex/klu_solve_complex.c \
	scce-klu-complex/klu_sort_complex.c \
	scce-klu-complex/klu_tsolve_complex.c \
	scce-klu-complex/klu_utils_complex.c

# ngspice: frontend
SOURCES += \
	ngspice-sources/ngspice/src/frontend/arg.c \
	ngspice-sources/ngspice/src/frontend/aspice.c \
	ngspice-sources/ngspice/src/frontend/breakp2.c \
	ngspice-sources/ngspice/src/frontend/breakp.c \
	ngspice-sources/ngspice/src/frontend/circuits.c \
	ngspice-sources/ngspice/src/frontend/com_ahelp.c \
	ngspice-sources/ngspice/src/frontend/com_alias.c \
	ngspice-sources/ngspice/src/frontend/com_asciiplot.c \
	ngspice-sources/ngspice/src/frontend/com_cdump.c \
	ngspice-sources/ngspice/src/frontend/com_chdir.c \
	ngspice-sources/ngspice/src/frontend/com_compose.c \
	ngspice-sources/ngspice/src/frontend/com_display.c \
	ngspice-sources/ngspice/src/frontend/com_dl.c \
	ngspice-sources/ngspice/src/frontend/com_dump.c \
	ngspice-sources/ngspice/src/frontend/com_echo.c \
	ngspice-sources/ngspice/src/frontend/com_fft.c \
	ngspice-sources/ngspice/src/frontend/com_fileio.c \
	ngspice-sources/ngspice/src/frontend/com_ghelp.c \
	ngspice-sources/ngspice/src/frontend/com_gnuplot.c \
	ngspice-sources/ngspice/src/frontend/com_hardcopy.c \
	ngspice-sources/ngspice/src/frontend/com_help.c \
	ngspice-sources/ngspice/src/frontend/com_history.c \
	ngspice-sources/ngspice/src/frontend/com_let.c \
	ngspice-sources/ngspice/src/frontend/commands.c \
	ngspice-sources/ngspice/src/frontend/com_measure2.c \
	ngspice-sources/ngspice/src/frontend/com_option.c \
	ngspice-sources/ngspice/src/frontend/com_plot.c \
	ngspice-sources/ngspice/src/frontend/com_rehash.c \
	ngspice-sources/ngspice/src/frontend/com_set.c \
	ngspice-sources/ngspice/src/frontend/com_setscale.c \
	ngspice-sources/ngspice/src/frontend/com_shell.c \
	ngspice-sources/ngspice/src/frontend/com_shift.c \
	ngspice-sources/ngspice/src/frontend/com_state.c \
	ngspice-sources/ngspice/src/frontend/com_strcmp.c \
	ngspice-sources/ngspice/src/frontend/com_sysinfo.c \
	ngspice-sources/ngspice/src/frontend/com_unset.c \
	ngspice-sources/ngspice/src/frontend/com_wr_ic.c \
	ngspice-sources/ngspice/src/frontend/control.c \
	ngspice-sources/ngspice/src/frontend/cpitf.c \
	ngspice-sources/ngspice/src/frontend/define.c \
	ngspice-sources/ngspice/src/frontend/device.c \
	ngspice-sources/ngspice/src/frontend/diff.c \
	ngspice-sources/ngspice/src/frontend/dimens.c \
	ngspice-sources/ngspice/src/frontend/display.c \
	ngspice-sources/ngspice/src/frontend/dotcards.c \
	uxhw-modifications/dvec.c \
	uxhw-modifications/error.c \
	ngspice-sources/ngspice/src/frontend/evaluate.c \
	ngspice-sources/ngspice/src/frontend/fourier.c \
	ngspice-sources/ngspice/src/frontend/ftesopt.c \
	ngspice-sources/ngspice/src/frontend/gens.c \
	uxhw-modifications/get_avail_mem_size.c \
	uxhw-modifications/get_phys_mem_size.c \
	uxhw-modifications/get_resident_set_size.c \
	ngspice-sources/ngspice/src/frontend/hcomp.c \
	ngspice-sources/ngspice/src/frontend/hpgl.c \
	ngspice-sources/ngspice/src/frontend/init.c \
	ngspice-sources/ngspice/src/frontend/inp.c \
	ngspice-sources/ngspice/src/frontend/inpcom.c \
	ngspice-sources/ngspice/src/frontend/inpcompat.c \
	ngspice-sources/ngspice/src/frontend/inpc_probe.c \
	ngspice-sources/ngspice/src/frontend/interp.c \
	ngspice-sources/ngspice/src/frontend/inventory.c \
	ngspice-sources/ngspice/src/frontend/linear.c \
	ngspice-sources/ngspice/src/frontend/logicexp.c \
	ngspice-sources/ngspice/src/frontend/measure.c \
	ngspice-sources/ngspice/src/frontend/misccoms.c \
	ngspice-sources/ngspice/src/frontend/miscvars.c \
	ngspice-sources/ngspice/src/frontend/mw_coms.c \
	ngspice-sources/ngspice/src/frontend/newcoms.c
# ngspice: frontend/numparam
SOURCES += \
	ngspice-sources/ngspice/src/frontend/numparam/mystring.c \
	ngspice-sources/ngspice/src/frontend/numparam/spicenum.c \
	ngspice-sources/ngspice/src/frontend/numparam/xpressn.c
# ngspice: frontend
SOURCES += \
	ngspice-sources/ngspice/src/frontend/nutinp.c \
	ngspice-sources/ngspice/src/frontend/nutmegif.c \
	ngspice-sources/ngspice/src/frontend/options.c \
	ngspice-sources/ngspice/src/frontend/outitf.c \
	ngspice-sources/ngspice/src/frontend/parse.c
# ngspice: frontend/parser
SOURCES += \
	ngspice-sources/ngspice/src/frontend/parser/backq.c \
	ngspice-sources/ngspice/src/frontend/parser/complete.c \
	ngspice-sources/ngspice/src/frontend/parser/cshpar.c \
	ngspice-sources/ngspice/src/frontend/parser/glob.c \
	ngspice-sources/ngspice/src/frontend/parser/input.c \
	ngspice-sources/ngspice/src/frontend/parser/lexical.c \
	ngspice-sources/ngspice/src/frontend/parser/numparse.c \
	ngspice-sources/ngspice/src/frontend/parser/std.c \
	ngspice-sources/ngspice/src/frontend/parser/unixcom.c
# ngspice: frontend/plotting
SOURCES += \
	ngspice-sources/ngspice/src/frontend/plotting/agraf.c \
	ngspice-sources/ngspice/src/frontend/plotting/clip.c \
	ngspice-sources/ngspice/src/frontend/plotting/gnuplot.c \
	ngspice-sources/ngspice/src/frontend/plotting/graf.c \
	ngspice-sources/ngspice/src/frontend/plotting/graphdb.c \
	ngspice-sources/ngspice/src/frontend/plotting/grid.c \
	ngspice-sources/ngspice/src/frontend/plotting/plot5.c \
	ngspice-sources/ngspice/src/frontend/plotting/plotcurv.c \
	ngspice-sources/ngspice/src/frontend/plotting/plotit.c \
	ngspice-sources/ngspice/src/frontend/plotting/plotting.c \
	ngspice-sources/ngspice/src/frontend/plotting/pvec.c
# ngspice: frontend
SOURCES += \
	ngspice-sources/ngspice/src/frontend/points.c \
	ngspice-sources/ngspice/src/frontend/postcoms.c \
	ngspice-sources/ngspice/src/frontend/postsc.c \
	ngspice-sources/ngspice/src/frontend/quote.c \
	ngspice-sources/ngspice/src/frontend/rawfile.c \
	ngspice-sources/ngspice/src/frontend/resource.c \
	ngspice-sources/ngspice/src/frontend/runcoms2.c \
	ngspice-sources/ngspice/src/frontend/runcoms.c \
	ngspice-sources/ngspice/src/frontend/shyu.c \
	uxhw-modifications/signal_handler.c \
	ngspice-sources/ngspice/src/frontend/spec.c \
	ngspice-sources/ngspice/src/frontend/spiceif.c \
	ngspice-sources/ngspice/src/frontend/streams.c \
	ngspice-sources/ngspice/src/frontend/subckt.c \
	ngspice-sources/ngspice/src/frontend/svg.c \
	ngspice-sources/ngspice/src/frontend/terminal.c
# ngspice: frontend/trannoise
SOURCES += \
	ngspice-sources/ngspice/src/frontend/trannoise/1-f-code.c \
	ngspice-sources/ngspice/src/frontend/trannoise/FastNorm3.c \
	ngspice-sources/ngspice/src/frontend/trannoise/wallace.c
# ngspice: frontend
SOURCES += \
	ngspice-sources/ngspice/src/frontend/typesdef.c \
	ngspice-sources/ngspice/src/frontend/udevices.c \
	ngspice-sources/ngspice/src/frontend/variable.c \
	ngspice-sources/ngspice/src/frontend/vectors.c
# ngspice: frontend/wdisp
SOURCES += \
	ngspice-sources/ngspice/src/frontend/wdisp/wincolor.c \
	ngspice-sources/ngspice/src/frontend/wdisp/windisp.c \
	ngspice-sources/ngspice/src/frontend/wdisp/winprint.c
# ngspice: frontend
SOURCES += \
	ngspice-sources/ngspice/src/frontend/where.c
# ngspice: maths/cmaths
SOURCES += \
	ngspice-sources/ngspice/src/maths/cmaths/cmath1.c \
	ngspice-sources/ngspice/src/maths/cmaths/cmath2.c \
	ngspice-sources/ngspice/src/maths/cmaths/cmath3.c \
	ngspice-sources/ngspice/src/maths/cmaths/cmath4.c
# ngspice: maths/dense
SOURCES += \
	ngspice-sources/ngspice/src/maths/dense/dense.c
# ngspice: maths/deriv
SOURCES += \
	ngspice-sources/ngspice/src/maths/deriv/atander.c \
	ngspice-sources/ngspice/src/maths/deriv/cosderiv.c \
	ngspice-sources/ngspice/src/maths/deriv/cubeder.c \
	ngspice-sources/ngspice/src/maths/deriv/divderiv.c \
	ngspice-sources/ngspice/src/maths/deriv/equalder.c \
	ngspice-sources/ngspice/src/maths/deriv/expderiv.c \
	ngspice-sources/ngspice/src/maths/deriv/invderiv.c \
	ngspice-sources/ngspice/src/maths/deriv/multder.c \
	ngspice-sources/ngspice/src/maths/deriv/plusder.c \
	ngspice-sources/ngspice/src/maths/deriv/powderiv.c \
	ngspice-sources/ngspice/src/maths/deriv/sqrtder.c \
	ngspice-sources/ngspice/src/maths/deriv/tanderiv.c \
	ngspice-sources/ngspice/src/maths/deriv/timesder.c
# ngspice: maths/fft
SOURCES += \
	ngspice-sources/ngspice/src/maths/fft/fftext.c \
	ngspice-sources/ngspice/src/maths/fft/fftlib.c \
	ngspice-sources/ngspice/src/maths/fft/matlib.c
# ngspice: maths/KLU
SOURCES += \
	ngspice-sources/ngspice/src/maths/KLU/amd_1.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_2.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_aat.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_control.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_defaults.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_dump.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_global.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_info.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_order.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_postorder.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_post_tree.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_preprocess.c \
	ngspice-sources/ngspice/src/maths/KLU/amd_valid.c \
	ngspice-sources/ngspice/src/maths/KLU/btf_maxtrans.c \
	ngspice-sources/ngspice/src/maths/KLU/btf_order.c \
	ngspice-sources/ngspice/src/maths/KLU/btf_strongcomp.c \
	ngspice-sources/ngspice/src/maths/KLU/colamd.c \
	ngspice-sources/ngspice/src/maths/KLU/colamd_global.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_analyze.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_analyze_given.c \
	ngspice-sources/ngspice/src/maths/KLU/klu.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_defaults.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_diagnostics.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_dump.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_extract.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_factor.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_free_numeric.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_free_symbolic.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_kernel.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_memory.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_multiply.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_refactor.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_scale.c \
	ngspice-sources/ngspice/src/maths/KLU/klusmp.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_solve.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_sort.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_tsolve.c \
	ngspice-sources/ngspice/src/maths/KLU/klu_utils.c
# ngspice: maths/misc
SOURCES += \
	ngspice-sources/ngspice/src/maths/misc/accuracy.c \
	ngspice-sources/ngspice/src/maths/misc/bernoull.c \
	ngspice-sources/ngspice/src/maths/misc/equality.c \
	ngspice-sources/ngspice/src/maths/misc/isinf.c \
	ngspice-sources/ngspice/src/maths/misc/isnan.c \
	ngspice-sources/ngspice/src/maths/misc/logb.c \
	ngspice-sources/ngspice/src/maths/misc/norm.c \
	ngspice-sources/ngspice/src/maths/misc/randnumb.c \
	ngspice-sources/ngspice/src/maths/misc/scalb.c
# ngspice: maths/ni
SOURCES += \
	ngspice-sources/ngspice/src/maths/ni/niaciter.c \
	ngspice-sources/ngspice/src/maths/ni/nicomcof.c \
	ngspice-sources/ngspice/src/maths/ni/niconv.c \
	ngspice-sources/ngspice/src/maths/ni/nidest.c \
	ngspice-sources/ngspice/src/maths/ni/niditer.c \
	ngspice-sources/ngspice/src/maths/ni/niinit.c \
	ngspice-sources/ngspice/src/maths/ni/niinteg.c \
	ngspice-sources/ngspice/src/maths/ni/niiter.c \
	ngspice-sources/ngspice/src/maths/ni/niniter.c \
	ngspice-sources/ngspice/src/maths/ni/nipred.c \
	ngspice-sources/ngspice/src/maths/ni/nipzmeth.c \
	ngspice-sources/ngspice/src/maths/ni/nireinit.c \
	ngspice-sources/ngspice/src/maths/ni/nisenre.c
# ngspice: maths/poly
SOURCES += \
	ngspice-sources/ngspice/src/maths/poly/interpolate.c \
	ngspice-sources/ngspice/src/maths/poly/polyderiv.c \
	ngspice-sources/ngspice/src/maths/poly/polyeval.c \
	ngspice-sources/ngspice/src/maths/poly/polyfit.c
# ngspice: maths/sparse
SOURCES += \
	ngspice-sources/ngspice/src/maths/sparse/spalloc.c \
	ngspice-sources/ngspice/src/maths/sparse/spbuild.c \
	ngspice-sources/ngspice/src/maths/sparse/spextra.c \
	ngspice-sources/ngspice/src/maths/sparse/spfactor.c \
	ngspice-sources/ngspice/src/maths/sparse/spoutput.c \
	ngspice-sources/ngspice/src/maths/sparse/spsolve.c \
	ngspice-sources/ngspice/src/maths/sparse/sputils.c
# ngspice: misc
SOURCES += \
	ngspice-sources/ngspice/src/misc/alloc.c \
	ngspice-sources/ngspice/src/misc/dstring.c \
	uxhw-modifications/dup2.c \
	ngspice-sources/ngspice/src/misc/getopt_long_bsd.c \
	ngspice-sources/ngspice/src/misc/hash.c \
	ngspice-sources/ngspice/src/misc/ivars.c \
	ngspice-sources/ngspice/src/misc/misc_time.c \
	ngspice-sources/ngspice/src/misc/mktemp.c \
	ngspice-sources/ngspice/src/misc/printnum.c \
	ngspice-sources/ngspice/src/misc/string.c \
	ngspice-sources/ngspice/src/misc/tilde.c \
	ngspice-sources/ngspice/src/misc/util.c \
	ngspice-sources/ngspice/src/misc/wlist.c
# ngspice: spicelib/analysis
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/analysis/acan.c \
	ngspice-sources/ngspice/src/spicelib/analysis/acaskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/acsetp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/analysis.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktacct.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktacdum.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktaskaq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktasknq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktbkdum.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktclrbk.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktdelt.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktdest.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktdisto.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktdlti.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktdltm.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktdltn.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktdojob.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktdump.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktfbran.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktfnda.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktfndm.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktfnode.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktftask.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktgrnd.c \
	ngspice-sources/ngspice/src/spicelib/analysis/ckti2nod.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktic.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktlnkeq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktload.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktmapn.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktmask.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktmcrt.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktmkcur.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktmknod.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktmkvol.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktmpar.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktnames.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktncdump.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktnewan.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktneweq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktnewn.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktnodn.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktnoise.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktntask.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktnum2n.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktop.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktparam.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktpmnam.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktpname.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktpzld.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktpzset.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktpzstr.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktsens.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktsetap.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktsetbk.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktsetnp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktsetup.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktsgen.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktsopt.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktspdum.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktspnoise.c \
	ngspice-sources/ngspice/src/spicelib/analysis/ckttemp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/cktterr.c \
	ngspice-sources/ngspice/src/spicelib/analysis/ckttroub.c \
	ngspice-sources/ngspice/src/spicelib/analysis/ckttrunc.c \
	ngspice-sources/ngspice/src/spicelib/analysis/ckttyplk.c \
	ngspice-sources/ngspice/src/spicelib/analysis/daskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dcoaskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dcop.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dcosetp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dctaskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dctran.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dctrcurv.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dctsetp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/distoan.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dkerproc.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dloadfns.c \
	ngspice-sources/ngspice/src/spicelib/analysis/dsetparm.c \
	ngspice-sources/ngspice/src/spicelib/analysis/naskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/nevalsrc.c \
	ngspice-sources/ngspice/src/spicelib/analysis/ninteg.c \
	ngspice-sources/ngspice/src/spicelib/analysis/noisean.c \
	ngspice-sources/ngspice/src/spicelib/analysis/noisesp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/nsetparm.c \
	ngspice-sources/ngspice/src/spicelib/analysis/optran.c \
	ngspice-sources/ngspice/src/spicelib/analysis/pzan.c \
	ngspice-sources/ngspice/src/spicelib/analysis/pzaskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/pzsetp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/sensaskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/senssetp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/span.c \
	ngspice-sources/ngspice/src/spicelib/analysis/spaskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/spsetp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/tfanal.c \
	ngspice-sources/ngspice/src/spicelib/analysis/tfaskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/tfsetp.c \
	ngspice-sources/ngspice/src/spicelib/analysis/tranaskq.c \
	ngspice-sources/ngspice/src/spicelib/analysis/traninit.c \
	ngspice-sources/ngspice/src/spicelib/analysis/transetp.c
# ngspice: spicelib/devices/asrc
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcacld.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcask.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcbindCSC.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrc.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcconv.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcdel.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcdest.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcfbr.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcload.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcpar.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcpzld.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrcset.c \
	ngspice-sources/ngspice/src/spicelib/devices/asrc/asrctemp.c
# ngspice: spicelib/devices/bjt
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtacld.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtask.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtbindCSC.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjt.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtconv.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtdel.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtdisto.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtdset.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtgetic.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtload.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtmask.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtmpar.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtnoise.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtparam.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtpzld.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtsacl.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtsetup.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtsload.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtsoachk.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtsprt.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtsset.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjtsupd.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjttemp.c \
	ngspice-sources/ngspice/src/spicelib/devices/bjt/bjttrunc.c
# ngspice: spicelib/devices/bsim1
SOURCES += \
# ngspice: spicelib/devices/bsim2
SOURCES += \
# ngspice: spicelib/devices/bsim3
SOURCES += \
# ngspice: spicelib/devices/bsim3soi_dd
SOURCES += \
# ngspice: spicelib/devices/bsim3soi_fd
SOURCES += \
# ngspice: spicelib/devices/bsim3soi_pd
SOURCES += \
# ngspice: spicelib/devices/bsim3v0
SOURCES += \
# ngspice: spicelib/devices/bsim3v1
SOURCES += \
# ngspice: spicelib/devices/bsim3v32
SOURCES += \
# ngspice: spicelib/devices/bsim4
SOURCES += \
# ngspice: spicelib/devices/bsim4v5
SOURCES += \
# ngspice: spicelib/devices/bsim4v6
SOURCES += \
# ngspice: spicelib/devices/bsim4v7
SOURCES += \
# ngspice: spicelib/devices/bsimsoi
SOURCES += \
# ngspice: spicelib/devices/cap
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capacld.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capask.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capbindCSC.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/cap.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capgetic.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capload.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capmask.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capmpar.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capparam.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/cappzld.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capsacl.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capsetup.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capsload.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capsoachk.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capsprt.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capsset.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/capsupd.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/captemp.c \
	ngspice-sources/ngspice/src/spicelib/devices/cap/captrunc.c
# ngspice: spicelib/devices/cccs
SOURCES += \
# ngspice: spicelib/devices/ccvs
SOURCES += \
# ngspice: spicelib/devices
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/cktaccept.c \
	ngspice-sources/ngspice/src/spicelib/devices/cktask.c \
	ngspice-sources/ngspice/src/spicelib/devices/cktbindnode.c \
	ngspice-sources/ngspice/src/spicelib/devices/cktcrte.c \
	ngspice-sources/ngspice/src/spicelib/devices/cktfinddev.c \
	ngspice-sources/ngspice/src/spicelib/devices/cktinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/cktsoachk.c
# ngspice: spicelib/devices/cpl
SOURCES += \
# ngspice: spicelib/devices/csw
SOURCES += \
# ngspice: spicelib/devices
SOURCES += \
	uxhw-modifications/dev.c \
	ngspice-sources/ngspice/src/spicelib/devices/devsup.c
# ngspice: spicelib/devices/dio
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/dio/dioacld.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/dioask.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diobindCSC.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/dio.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/dioconv.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diodisto.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diodset.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diogetic.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/dioinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/dioload.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diomask.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diompar.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/dionoise.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/dioparam.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diopzld.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diosacl.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diosetup.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diosload.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diosoachk.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diosprt.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diosset.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diosupd.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diotemp.c \
	ngspice-sources/ngspice/src/spicelib/devices/dio/diotrunc.c
# ngspice: spicelib/devices/hfet1
SOURCES += \
# ngspice: spicelib/devices/hfet2
SOURCES += \
# ngspice: spicelib/devices/hicum2
SOURCES += \
# ngspice: spicelib/devices/hisim2
SOURCES += \
# ngspice: spicelib/devices/hisimhv1
SOURCES += \
# ngspice: spicelib/devices/hisimhv2
SOURCES += \
# ngspice: spicelib/devices/ind
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indacld.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indask.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indbindCSC.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/ind.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indload.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indmask.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indmpar.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indparam.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indpzld.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indsacl.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indsetup.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indsload.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indsprt.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indsset.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indsupd.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indtemp.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/indtrunc.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/mutacld.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/mutask.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/mutbindCSC.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/mutparam.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/mutpzld.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/mutsetup.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/mutsprt.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/mutsset.c \
	ngspice-sources/ngspice/src/spicelib/devices/ind/muttemp.c
# ngspice: spicelib/devices/isrc
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/isrc/isrcacct.c \
	ngspice-sources/ngspice/src/spicelib/devices/isrc/isrcacld.c \
	ngspice-sources/ngspice/src/spicelib/devices/isrc/isrcask.c \
	ngspice-sources/ngspice/src/spicelib/devices/isrc/isrc.c \
	ngspice-sources/ngspice/src/spicelib/devices/isrc/isrcdel.c \
	ngspice-sources/ngspice/src/spicelib/devices/isrc/isrcinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/isrc/isrcload.c \
	ngspice-sources/ngspice/src/spicelib/devices/isrc/isrcpar.c \
	ngspice-sources/ngspice/src/spicelib/devices/isrc/isrctemp.c
# ngspice: spicelib/devices/jfet2
SOURCES += \
# ngspice: spicelib/devices/jfet
SOURCES += \
# ngspice: spicelib/devices
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/limit.c
# ngspice: spicelib/devices/ltra
SOURCES += \
# ngspice: spicelib/devices/mesa
SOURCES += \
# ngspice: spicelib/devices/mes
SOURCES += \
# ngspice: spicelib/devices/mos1
SOURCES += \
# ngspice: spicelib/devices/mos2
SOURCES += \
# ngspice: spicelib/devices/mos3
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3acld.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3ask.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3bindCSC.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3conv.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3del.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3dist.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3dset.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3ic.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3init.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3load.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3mask.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3mpar.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3noi.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3par.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3pzld.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3sacl.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3set.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3sld.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3sprt.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3sset.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3supd.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3temp.c \
	ngspice-sources/ngspice/src/spicelib/devices/mos3/mos3trun.c
# ngspice: spicelib/devices/mos6
SOURCES += \
# ngspice: spicelib/devices/mos9
SOURCES += \
# ngspice: spicelib/devices/res
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/res/resask.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/resbindCSC.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/res.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/resinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/resload.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/resmask.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/resmpar.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/resnoise.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/resparam.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/respzld.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/ressacl.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/ressetup.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/ressload.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/ressoachk.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/ressprt.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/ressset.c \
	ngspice-sources/ngspice/src/spicelib/devices/res/restemp.c
# ngspice: spicelib/devices/soi3
SOURCES += \
# ngspice: spicelib/devices/sw
SOURCES += \
# ngspice: spicelib/devices/tra
SOURCES += \
# ngspice: spicelib/devices/txl
SOURCES += \
# ngspice: spicelib/devices/urc
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/urc/urcask.c \
	ngspice-sources/ngspice/src/spicelib/devices/urc/urc.c \
	ngspice-sources/ngspice/src/spicelib/devices/urc/urcinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/urc/urcmask.c \
	ngspice-sources/ngspice/src/spicelib/devices/urc/urcmpar.c \
	ngspice-sources/ngspice/src/spicelib/devices/urc/urcparam.c \
	ngspice-sources/ngspice/src/spicelib/devices/urc/urcsetup.c
# ngspice: spicelib/devices/vbic
SOURCES += \
# ngspice: spicelib/devices/vccs
SOURCES += \
# ngspice: spicelib/devices/vcvs
SOURCES += \
# ngspice: spicelib/devices/vdmos
SOURCES += \
# ngspice: spicelib/devices/vsrc
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcacct.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcacld.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcask.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcbindCSC.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrc.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcdel.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcfbr.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcinit.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcload.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcpar.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcpzld.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcpzs.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrcset.c \
	ngspice-sources/ngspice/src/spicelib/devices/vsrc/vsrctemp.c
# ngspice: spicelib/parser
SOURCES += \
	ngspice-sources/ngspice/src/spicelib/parser/ifeval.c \
	ngspice-sources/ngspice/src/spicelib/parser/ifnewuid.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2b.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2c.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2d.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2dot.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2e.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2f.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2g.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2h.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2i.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2j.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2k.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2l.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2m.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2o.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2p.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2q.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2r.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2s.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2t.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2u.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2v.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2w.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2y.c \
	ngspice-sources/ngspice/src/spicelib/parser/inp2z.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpaname.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpapnam.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpcfix.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpdomod.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpdoopt.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpdpar.c \
	ngspice-sources/ngspice/src/spicelib/parser/inperrc.c \
	ngspice-sources/ngspice/src/spicelib/parser/inperror.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpeval.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpfindl.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpfindv.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpgmod.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpgstr.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpgtitl.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpgtok.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpptree.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpgval.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpkmods.c \
	ngspice-sources/ngspice/src/spicelib/parser/inplist.c \
	ngspice-sources/ngspice/src/spicelib/parser/inplkmod.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpmkmod.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpmktmp.c \
	ngspice-sources/ngspice/src/spicelib/parser/inppas1.c \
	ngspice-sources/ngspice/src/spicelib/parser/inppas2.c \
	ngspice-sources/ngspice/src/spicelib/parser/inppas3.c \
	ngspice-sources/ngspice/src/spicelib/parser/inppas4.c \
	ngspice-sources/ngspice/src/spicelib/parser/inppname.c \
	ngspice-sources/ngspice/src/spicelib/parser/inpsymt.c \
	ngspice-sources/ngspice/src/spicelib/parser/inptyplk.c \
	ngspice-sources/ngspice/src/spicelib/parser/ptfuncs.c \
	ngspice-sources/ngspice/src/spicelib/parser/sperror.c

# Compiler flags for SCCE
#
#	No -Wno- flags here. Makefile.pro line 82 does
#	    CFLAGS += $(INC_FLAGS) -Wall ... $(OPTFLAGS) ...
#	which appends -Wall AFTER everything in this file, so any -Wno- flag set
#	here is re-enabled and silently does nothing. Verified, 75
#	unused-but-set-variable warnings survived them. Suppressing the upstream
#	ngspice warnings needs a change after that line, and the benchmarking
#	automation replaces Makefile.pro with its own copy, so there is no durable
#	hook. The device trim below is the better fix anyway, since it stops those
#	files being compiled at all.
#
CFLAGS = \
	-DHAVE_CONFIG_H \
	-DSHARED_MODULE \
	-I../ngspice-scce-include \
	-I../submodules/ngspice/src/include \
	-I../submodules/ngspice/src/spicelib/devices \
	-I../submodules/ngspice/src/frontend \
	-I../submodules/ngspice/src/frontend/numparam \
	-I../submodules/ngspice/src/frontend/wdisp \
	-I../submodules/ngspice/src/maths/dense \
	-I../submodules/ngspice/src/maths/poly \
	-I../ngspice-scce-generated/frontend \
	-I../ngspice-scce-generated/spicelib/parser \
	-I../submodules/ngspice/src/spicelib/parser \
	-I../submodules/ngspice/src \
	-I.

# C++ compiler flags (for HICUM2 device model — needs cppduals headers)
CXXFLAGS = $(CFLAGS) -I../submodules/ngspice/src/include/cppduals -std=c++11

#
#	Only the values declared `uncertain` carry distributions: the injected
#	shifts and the swept output of the propagate sweep in kernel.c. Every
#	double inside ngspice stays plain, so the uncertainty pass leaves ngspice
#	alone. Without it the pass instruments all of ngspice, and -S 0 alone ran
#	past the 8 GB of C0Pro-Jupiter-S on SCCE.
#
ENABLE_UNCERTAIN_TYPE_MODIFIER = ON

#
#	SIGNALOID UXHW MODIFICATION
#	What:	UXHW_PLAIN_MEMORY_LOOPS = ON routes memset, memcpy, memmove, bzero
#		and calloc in every C source to the plain loops of
#		uxhw-modifications/uxhw-plain-memory.h, and stops clang turning
#		loops into those calls (loop-idiom recognition).
#	Why:	The C library memory routines are slow on UxHw cores. The
#		loops copy bytes, not distributions, which is safe here because
#		nothing inside ngspice is distributional in this build.
#	How:	On by default. Set UXHW_PLAIN_MEMORY_LOOPS = OFF on the make
#		command line to keep the library routines.
#
UXHW_PLAIN_MEMORY_LOOPS ?= ON

ifeq ($(UXHW_PLAIN_MEMORY_LOOPS),ON)
CFLAGS += \
	-include uxhw-modifications/uxhw-plain-memory.h \
	-fno-builtin-memset \
	-fno-builtin-memcpy \
	-fno-builtin-memmove \
	-fno-builtin-bzero
endif
