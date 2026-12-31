#pragma once
// Byte indices in the legacy preset payload.

enum
{/*OD on*/
	od_on,/*preamp_on*/
	preamp_on,/*amp_on*/
	amp_on,/*cab_on*/
	cab_on,/*eq_on*/
	eq_on,
	/*eq position*/eq_po,/*er_on*/
	er_on,/*eq*/
	eq1,
	eq2,
	eq3,
	eq4,
	eq5,/*preamp vol*/
	preamp_vol,
	preamp_lo,
	preamp_mi,
	preamp_hi,
	preamp_pos,
	/*amplif*/a_vol,/*presence*/
	presen_vol,/*amplifier slave*/
	amp_slave,
	a_t,/*rev_vol*/
	r_vol,/*rev type*/
	r_typ,/*rev time*/
	r_time,
	/*rev size*/r_size,/*rev dump*/
	r_dump,/*rev lp*/
	r_lp,/*rev hp*/
	r_hp,/*rev det*/
	r_det,/*rev diff*/
	r_diff,/*rev pred*/
	r_pre,
	/*rev tail*/rev_tail,/*delay vol*/
	d_vol,/*delay fed*/
	d_fed = 34,/*delay lp*/
	d_lp,/*delay hp*/
	d_hp,/*delay pan*/
	d_pan,
	/*delay2 vol*/dp_vol,/*delay2 pan*/
	dp_pan,/*delay2 tim*/
	dp_d,/*delay mod*/
	d_mod,/*delay rate*/
	d_ra,/*delay dir*/
	d_dir,
	/*delay tim hi*/d_tim_hi,/*delay tim lo*/
	d_tim_lo,/*delay tap type*/
	d_tap_t,/*delay tail*/
	d_tail,/*ear vol*/
	ear_del_vol,
	/*ear size*/ear_del_size,/*pres_vol*/
	pres_lev,/*cab*/
	cab_vol,/*od type*/
	od_typ,/*od volum*/
	od_vol,
	/*compr on*/compr_on,/*c thr*/
	c_thr,/*c rat*/
	c_rat,/*c vol*/
	c_vol,/*c a*/
	c_at,/*c re*/
	c_rel,/*od low*/
	od_low,
	/*od mid*/od_mid,/*od high*/
	od_high,/*eq band freq*/
	fr1,
	fr2,
	fr3,
	fr4,
	fr5,/*eq band q*/
	q1,
	q2,
	q3,
	q4,
	q5,/*presence*/
	pr_on,
	/*lohi*/lop,
	hip,
	hip_on,
	lop_on,/*fx type*/
	fx_type,/*FS On*/
	Ng,
	Ng_th,
	Ng_th_,
	Compres,
	Pr,
	Pr_,
	Amp,
	Cab,
	Equa,
	LPF,
	HPF,
	Presenc,
	FX,
	FX_typ,
	Tun_on,
	Cl_volum,
	Cl_volum_,
	Od_vol,
	Od_vol_,
	Pr_low,
	Pr_low_,
	Pr_mid,
	Pr_mid_,
	Pr_hi,
	Pr_hi_,
	Od_low,
	Od_low_,
	Od_mid,
	Od_mid_,
	Od_hi,
	Od_hi_,
	Amp_volum,
	Amp_volum_,
	Amp_slave,
	Amp_slave_,
	Amp_presence,
	Amp_presence_,
	Del_volume,
	Del_volume_,
	Ear_volume,
	Ear_volume_,
	Rev_volume,
	Rev_volume_,
	/*FS On1*/sel_ng,
	sel_ng_th,
	sel_compr,
	sel_pr,
	sel_cl_vol,
	sel_dr_vol,
	sel_cl_low,
	sel_cl_mid,
	sel_cl_hi,
	sel_dr_low,
	sel_dr_mid,
	sel_dr_hi,
	sel_amp,
	sel_amp_vol,
	sel_amp_sl,
	sel_amp_pres,
	sel_cabsim,
	sel_eq,
	sel_lopass,
	sel_hipass,
	sel_pres,
	sel_eff,
	sel_eff_t,
	sel_del_v,
	set_ear_v,
	sel_rev_v,
	sel_tun_on,
	/*expr preset*/ex_pr_lo,
	ex_pr_hi,/*expr prmp*/
	ex_cln_lo,
	ex_cln_hi,
	ex_drv_lo,
	ex_drv_hi,/*expr amp vol*/
	ex_am_vo_lo,
	ex_am_vo_hi,
	/*expr amp sl*/ex_am_sl_lo,
	ex_am_sl_hi,/*expr presen*/
	ex_presen_lo,
	ex_presen_hi,
	/*int fsw*/ifs_type,/*rev fed*/
	rev_fed,
	/*rev nofed val*/rev_nofed,/*del_ext_tap*/
	del_ex_tap,/*cab mix*/
	ir_mix,/*gat preset*/
	ga_on,
	ga_th,
	ga_at,
	ga_de,
	/*Preamp Gain*/prc_gain,
	prl_gain,
	prh_gain,
	prf_LP1,
	prf_LP1_st,
	prf_HP1,
	prf_HP1_st,
	prf_LP2,
	prf_LP2_st,
	prf_HP2,
	prf_HP2_st,
	pr_gain1,
	pr_over,
	/*phaz_on*/phaz_on,/*phaz mix*/
	ph_mix,/*phaz rat*/
	ph_rate,/*phaz center*/
	ph_cent,/*phaz width*/
	ph_width,/*phaz fb*/
	ph_fb,
	/*phaz stage*/ph_stag,/*phaz hpf*/
	ph_hpf,/*phaz poz*/
	ph_poz,

	/*flan_on*/flan_on,/*flan mix*/
	fl_mix,/*flan LFO*/
	fl_lfo,/*flan rate*/
	fl_rat,/*flan width*/
	fl_widt,/*flan delay*/
	fl_del,
	/*fl fb*/fl_fb,/*flan HPF*/
	fl_hpf,/*flan poz*/
	fl_poz,
	/*FS Phaser*/Phaz,/*FS Flang*/
	Flang,/*Sel*/
	sel_ph,
	sel_fl,/*ld low*/
	ld_low,/*ld mid*/
	ld_mid,/*ld high*/
	ld_high,
	/*over type*/pr_over_cl,
	pr_over_cr,
	pr_over_ld,/*peamp model*/
	reamp_mod_,
	sel_preamp_mod_,
	Lid_gain,
	Lid_gain_,
	Lid_vol,
	Lid_vol_,
	Lid_low,
	Lid_low_,
	Lid_mid,
	Lid_mid_,
	Lid_hig,
	Lid_hig_,
	/*sel*/sel_lid_gain,
	sel_lid_vol,
	sel_lid_low,
	sel_lid_mid,
	sel_lid_hig,
	/*FS preamp gain*/Preampgain,
	Preampgain_,
	Cranch_gain,
	Cranch_gain_,
	sel_cl_gain,
	sel_cr_gain,
	/*FS Tuner*/Tu,
	sel_tu,

	/*end*/pdCount
};
