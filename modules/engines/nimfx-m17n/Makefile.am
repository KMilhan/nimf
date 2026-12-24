SUBDIRS = icons

moduledir = $(libdir)/nimfx/modules
module_LTLIBRARIES = \
	libnimfx-m17n.la \
	libnimfx-m17n-am.la \
	libnimfx-m17n-ar.la \
	libnimfx-m17n-as.la \
	libnimfx-m17n-ath.la \
	libnimfx-m17n-be.la \
	libnimfx-m17n-bla.la \
	libnimfx-m17n-bn.la \
	libnimfx-m17n-bo.la \
	libnimfx-m17n-cmc.la \
	libnimfx-m17n-cr.la \
	libnimfx-m17n-cs.la \
	libnimfx-m17n-da.la \
	libnimfx-m17n-dv.la \
	libnimfx-m17n-el.la \
	libnimfx-m17n-eo.la \
	libnimfx-m17n-fa.la \
	libnimfx-m17n-fr.la \
	libnimfx-m17n-grc.la \
	libnimfx-m17n-gu.la \
	libnimfx-m17n-he.la \
	libnimfx-m17n-hr.la \
	libnimfx-m17n-hy.la \
	libnimfx-m17n-ii.la \
	libnimfx-m17n-iu.la \
	libnimfx-m17n-ka.la \
	libnimfx-m17n-kk.la \
	libnimfx-m17n-km.la \
	libnimfx-m17n-ks.la \
	libnimfx-m17n-lo.la \
	libnimfx-m17n-mai.la \
	libnimfx-m17n-my.la \
	libnimfx-m17n-nsk.la \
	libnimfx-m17n-oj.la \
	libnimfx-m17n-or.la \
	libnimfx-m17n-pa.la \
	libnimfx-m17n-ps.la \
	libnimfx-m17n-ru.la \
	libnimfx-m17n-sa.la \
	libnimfx-m17n-sd.la \
	libnimfx-m17n-si.la \
	libnimfx-m17n-sk.la \
	libnimfx-m17n-sr.la \
	libnimfx-m17n-sv.la \
	libnimfx-m17n-t.la \
	libnimfx-m17n-ta.la \
	libnimfx-m17n-tai.la \
	libnimfx-m17n-te.la \
	libnimfx-m17n-th.la \
	libnimfx-m17n-ug.la \
	libnimfx-m17n-uk.la \
	libnimfx-m17n-ur.la \
	libnimfx-m17n-uz.la \
	libnimfx-m17n-vi.la \
	libnimfx-m17n-yi.la

NIMFX_M17N_CFLAGS = \
	$(EXTRA_CFLAGS) \
	-I$(top_srcdir)/libnimfx \
	-DG_LOG_DOMAIN=\"nimfx\" \
	$(NIMFX_M17N_DEPS_CFLAGS)

NIMFX_M17N_ADD = \
	$(top_builddir)/libnimfx/libnimfx.la \
	$(top_builddir)/modules/engines/nimfx-m17n/libnimfx-m17n.la

gsettings_SCHEMAS = org.nimfx.engines.nimfx-m17n.gschema.xml

if M17N_1_8_0_AVAILABLE

module_LTLIBRARIES += \
	libnimfx-m17n-hi.la \
	libnimfx-m17n-hu.la \
	libnimfx-m17n-kn.la \
	libnimfx-m17n-ml.la \
	libnimfx-m17n-mr.la \
	libnimfx-m17n-ne.la

gsettings_SCHEMAS  += \
	org.nimfx.engines.nimfx-m17n-hi.gschema.xml \
	org.nimfx.engines.nimfx-m17n-hu.gschema.xml \
	org.nimfx.engines.nimfx-m17n-kn.gschema.xml \
	org.nimfx.engines.nimfx-m17n-ml.gschema.xml \
	org.nimfx.engines.nimfx-m17n-mr.gschema.xml \
	org.nimfx.engines.nimfx-m17n-ne.gschema.xml

libnimfx_m17n_hi_la_SOURCES      = nimfx-m17n-hi.c nimfx-m17n.h
libnimfx_m17n_hi_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_hi_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_hi_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_hi_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_hu_la_SOURCES      = nimfx-m17n-hu.c nimfx-m17n.h
libnimfx_m17n_hu_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_hu_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_hu_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_hu_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_kn_la_SOURCES      = nimfx-m17n-kn.c nimfx-m17n.h
libnimfx_m17n_kn_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_kn_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_kn_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_kn_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ml_la_SOURCES      = nimfx-m17n-ml.c nimfx-m17n.h
libnimfx_m17n_ml_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ml_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ml_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ml_la_DEPENDENCIES      = libnimfx-m17n.la

libnimfx_m17n_mr_la_SOURCES      = nimfx-m17n-mr.c nimfx-m17n.h
libnimfx_m17n_mr_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_mr_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_mr_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_mr_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ne_la_SOURCES      = nimfx-m17n-ne.c nimfx-m17n.h
libnimfx_m17n_ne_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ne_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ne_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ne_la_DEPENDENCIES = libnimfx-m17n.la

endif

@GSETTINGS_RULES@

libnimfx_m17n_la_SOURCES = nimfx-m17n.c nimfx-m17n.h
libnimfx_m17n_la_CFLAGS  = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_la_LDFLAGS = -avoid-version $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_la_LIBADD  = $(top_builddir)/libnimfx/libnimfx.la

libnimfx_m17n_am_la_SOURCES      = nimfx-m17n-am.c nimfx-m17n.h
libnimfx_m17n_am_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_am_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_am_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_am_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ar_la_SOURCES      = nimfx-m17n-ar.c nimfx-m17n.h
libnimfx_m17n_ar_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ar_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ar_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ar_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_as_la_SOURCES      = nimfx-m17n-as.c nimfx-m17n.h
libnimfx_m17n_as_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_as_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_as_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_as_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ath_la_SOURCES      = nimfx-m17n-ath.c nimfx-m17n.h
libnimfx_m17n_ath_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ath_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ath_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ath_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_be_la_SOURCES      = nimfx-m17n-be.c nimfx-m17n.h
libnimfx_m17n_be_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_be_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_be_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_be_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_bla_la_SOURCES      = nimfx-m17n-bla.c nimfx-m17n.h
libnimfx_m17n_bla_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_bla_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_bla_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_bla_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_bn_la_SOURCES      = nimfx-m17n-bn.c nimfx-m17n.h
libnimfx_m17n_bn_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_bn_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_bn_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_bn_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_bo_la_SOURCES      = nimfx-m17n-bo.c nimfx-m17n.h
libnimfx_m17n_bo_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_bo_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_bo_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_bo_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_cmc_la_SOURCES      = nimfx-m17n-cmc.c nimfx-m17n.h
libnimfx_m17n_cmc_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_cmc_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_cmc_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_cmc_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_cr_la_SOURCES      = nimfx-m17n-cr.c nimfx-m17n.h
libnimfx_m17n_cr_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_cr_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_cr_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_cr_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_cs_la_SOURCES      = nimfx-m17n-cs.c nimfx-m17n.h
libnimfx_m17n_cs_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_cs_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_cs_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_cs_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_da_la_SOURCES      = nimfx-m17n-da.c nimfx-m17n.h
libnimfx_m17n_da_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_da_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_da_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_da_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_dv_la_SOURCES      = nimfx-m17n-dv.c nimfx-m17n.h
libnimfx_m17n_dv_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_dv_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_dv_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_dv_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_el_la_SOURCES      = nimfx-m17n-el.c nimfx-m17n.h
libnimfx_m17n_el_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_el_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_el_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_el_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_eo_la_SOURCES      = nimfx-m17n-eo.c nimfx-m17n.h
libnimfx_m17n_eo_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_eo_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_eo_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_eo_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_fa_la_SOURCES      = nimfx-m17n-fa.c nimfx-m17n.h
libnimfx_m17n_fa_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_fa_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_fa_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_fa_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_fr_la_SOURCES      = nimfx-m17n-fr.c nimfx-m17n.h
libnimfx_m17n_fr_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_fr_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_fr_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_fr_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_grc_la_SOURCES      = nimfx-m17n-grc.c nimfx-m17n.h
libnimfx_m17n_grc_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_grc_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_grc_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_grc_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_gu_la_SOURCES      = nimfx-m17n-gu.c nimfx-m17n.h
libnimfx_m17n_gu_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_gu_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_gu_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_gu_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_he_la_SOURCES      = nimfx-m17n-he.c nimfx-m17n.h
libnimfx_m17n_he_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_he_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_he_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_he_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_hr_la_SOURCES      = nimfx-m17n-hr.c nimfx-m17n.h
libnimfx_m17n_hr_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_hr_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_hr_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_hr_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_hy_la_SOURCES      = nimfx-m17n-hy.c nimfx-m17n.h
libnimfx_m17n_hy_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_hy_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_hy_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_hy_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ii_la_SOURCES      = nimfx-m17n-ii.c nimfx-m17n.h
libnimfx_m17n_ii_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ii_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ii_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ii_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_iu_la_SOURCES      = nimfx-m17n-iu.c nimfx-m17n.h
libnimfx_m17n_iu_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_iu_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_iu_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_iu_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ka_la_SOURCES      = nimfx-m17n-ka.c nimfx-m17n.h
libnimfx_m17n_ka_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ka_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ka_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ka_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_kk_la_SOURCES      = nimfx-m17n-kk.c nimfx-m17n.h
libnimfx_m17n_kk_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_kk_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_kk_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_kk_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_km_la_SOURCES      = nimfx-m17n-km.c nimfx-m17n.h
libnimfx_m17n_km_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_km_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_km_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_km_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ks_la_SOURCES      = nimfx-m17n-ks.c nimfx-m17n.h
libnimfx_m17n_ks_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ks_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ks_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ks_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_lo_la_SOURCES      = nimfx-m17n-lo.c nimfx-m17n.h
libnimfx_m17n_lo_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_lo_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_lo_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_lo_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_mai_la_SOURCES      = nimfx-m17n-mai.c nimfx-m17n.h
libnimfx_m17n_mai_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_mai_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_mai_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_mai_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_my_la_SOURCES      = nimfx-m17n-my.c nimfx-m17n.h
libnimfx_m17n_my_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_my_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_my_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_my_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_nsk_la_SOURCES      = nimfx-m17n-nsk.c nimfx-m17n.h
libnimfx_m17n_nsk_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_nsk_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_nsk_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_nsk_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_oj_la_SOURCES      = nimfx-m17n-oj.c nimfx-m17n.h
libnimfx_m17n_oj_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_oj_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_oj_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_oj_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_or_la_SOURCES      = nimfx-m17n-or.c nimfx-m17n.h
libnimfx_m17n_or_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_or_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_or_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_or_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_pa_la_SOURCES      = nimfx-m17n-pa.c nimfx-m17n.h
libnimfx_m17n_pa_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_pa_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_pa_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_pa_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ps_la_SOURCES      = nimfx-m17n-ps.c nimfx-m17n.h
libnimfx_m17n_ps_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ps_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ps_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ps_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ru_la_SOURCES      = nimfx-m17n-ru.c nimfx-m17n.h
libnimfx_m17n_ru_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ru_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ru_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ru_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_sa_la_SOURCES      = nimfx-m17n-sa.c nimfx-m17n.h
libnimfx_m17n_sa_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_sa_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_sa_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_sa_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_sd_la_SOURCES      = nimfx-m17n-sd.c nimfx-m17n.h
libnimfx_m17n_sd_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_sd_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_sd_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_sd_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_si_la_SOURCES      = nimfx-m17n-si.c nimfx-m17n.h
libnimfx_m17n_si_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_si_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_si_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_si_la_DEPENDENCIES      = libnimfx-m17n.la

libnimfx_m17n_sk_la_SOURCES      = nimfx-m17n-sk.c nimfx-m17n.h
libnimfx_m17n_sk_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_sk_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_sk_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_sk_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_sr_la_SOURCES      = nimfx-m17n-sr.c nimfx-m17n.h
libnimfx_m17n_sr_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_sr_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_sr_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_sr_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_sv_la_SOURCES      = nimfx-m17n-sv.c nimfx-m17n.h
libnimfx_m17n_sv_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_sv_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_sv_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_sv_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_t_la_SOURCES      = nimfx-m17n-t.c nimfx-m17n.h
libnimfx_m17n_t_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_t_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_t_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_t_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ta_la_SOURCES      = nimfx-m17n-ta.c nimfx-m17n.h
libnimfx_m17n_ta_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ta_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ta_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ta_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_tai_la_SOURCES      = nimfx-m17n-tai.c nimfx-m17n.h
libnimfx_m17n_tai_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_tai_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_tai_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_tai_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_te_la_SOURCES      = nimfx-m17n-te.c nimfx-m17n.h
libnimfx_m17n_te_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_te_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_te_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_te_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_th_la_SOURCES      = nimfx-m17n-th.c nimfx-m17n.h
libnimfx_m17n_th_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_th_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_th_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_th_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ug_la_SOURCES      = nimfx-m17n-ug.c nimfx-m17n.h
libnimfx_m17n_ug_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ug_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ug_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ug_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_uk_la_SOURCES      = nimfx-m17n-uk.c nimfx-m17n.h
libnimfx_m17n_uk_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_uk_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_uk_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_uk_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_ur_la_SOURCES      = nimfx-m17n-ur.c nimfx-m17n.h
libnimfx_m17n_ur_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_ur_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_ur_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_ur_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_uz_la_SOURCES      = nimfx-m17n-uz.c nimfx-m17n.h
libnimfx_m17n_uz_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_uz_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_uz_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_uz_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_vi_la_SOURCES      = nimfx-m17n-vi.c nimfx-m17n.h
libnimfx_m17n_vi_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_vi_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_vi_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_vi_la_DEPENDENCIES = libnimfx-m17n.la

libnimfx_m17n_yi_la_SOURCES      = nimfx-m17n-yi.c nimfx-m17n.h
libnimfx_m17n_yi_la_CFLAGS       = $(NIMFX_M17N_CFLAGS)
libnimfx_m17n_yi_la_LDFLAGS      = -avoid-version -module $(NIMFX_M17N_DEPS_LIBS)
libnimfx_m17n_yi_la_LIBADD       = $(NIMFX_M17N_ADD)
libnimfx_m17n_yi_la_DEPENDENCIES = libnimfx-m17n.la

check_PROGRAMS = test-nimfx-m17n
TESTS = $(check_PROGRAMS)
test_nimfx_m17n_SOURCES = test-nimfx-m17n.c
test_nimfx_m17n_CFLAGS  = $(NIMFX_M17N_CFLAGS)
test_nimfx_m17n_LDFLAGS = $(NIMFX_M17N_DEPS_LIBS)
test_nimfx_m17n_LDADD   = $(NIMFX_M17N_ADD)

DISTCLEANFILES = Makefile.in

install-data-hook:
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-am.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-am.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ar.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ar.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-as.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-as.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ath.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ath.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-be.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-be.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-bla.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-bla.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-bn.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-bn.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-bo.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-bo.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-cmc.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-cmc.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-cr.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-cr.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-cs.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-cs.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-da.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-da.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-dv.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-dv.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-el.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-el.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-eo.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-eo.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-fa.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-fa.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-fr.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-fr.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-grc.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-grc.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-gu.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-gu.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-he.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-he.la
	-chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-hi.so -f
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-hi.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-hr.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-hr.la
	-chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-hu.so -f
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-hu.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-hy.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-hy.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ii.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ii.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-iu.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-iu.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ka.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ka.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-kk.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-kk.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-km.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-km.la
	-chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-kn.so -f
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-kn.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ks.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ks.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-lo.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-lo.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-mai.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-mai.la
	-chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ml.so -f
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ml.la
	-chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-mr.so -f
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-mr.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-my.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-my.la
	-chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ne.so -f
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ne.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-nsk.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-nsk.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-oj.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-oj.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-or.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-or.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-pa.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-pa.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ps.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ps.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ru.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ru.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-sa.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sa.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-sd.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sd.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-si.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-si.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-sk.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sk.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-sr.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sr.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-sv.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sv.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-t.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-t.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ta.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ta.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-tai.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-tai.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-te.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-te.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-th.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-th.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ug.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ug.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-uk.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-uk.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-ur.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ur.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-uz.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-uz.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-vi.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-vi.la
	chmod -x $(DESTDIR)$(moduledir)/libnimfx-m17n-yi.so
	rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-yi.la

uninstall-hook:
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-am.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ar.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-as.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ath.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-be.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-bla.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-bn.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-bo.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-cmc.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-cr.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-cs.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-da.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-dv.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-el.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-eo.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-fa.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-fr.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-grc.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-gu.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-he.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-hi.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-hr.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-hu.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-hy.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ii.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-iu.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ka.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-kk.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-km.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-kn.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ks.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-lo.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-mai.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ml.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-mr.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-my.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ne.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-nsk.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-oj.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-or.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-pa.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ps.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ru.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sa.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sd.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-si.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sk.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sr.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-sv.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-t.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ta.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-tai.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-te.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-th.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ug.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-uk.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-ur.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-uz.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-vi.so
	 rm    -f $(DESTDIR)$(moduledir)/libnimfx-m17n-yi.so
	-rmdir -p $(DESTDIR)$(moduledir)
