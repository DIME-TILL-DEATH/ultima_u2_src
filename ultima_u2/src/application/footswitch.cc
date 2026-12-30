#include "footswitch.h"

#include "gui.h"
#include "init.h"

//void controll_run(void)
bool controll_run(uint8_t f_sw_sel, uint8_t fs_but)
{
	for(uint8_t i = 0;i < 38;i++)
	{
		switch(i)
		{
		case 0:
			if(prog_data[sel_pr] == f_sw_sel)
			{
				m_vol_fl = 1;
				while(m_vol_fl != 2)
					;
				switch(prog_data[Pr])
				{
				case 0:
					break;
				case 1:
					prog_data[preamp_on] = fs_but;
					prog_data[od_on] = 0;
					gpioc.pin2_set();
					break;
				case 2:
					prog_data[preamp_on] = 1 - fs_but;
					prog_data[od_on] = 0;
					gpioc.pin2_set();
					break;
				case 3:
					prog_data[od_on] = fs_but;
					gpioc.pin3_reset();
					if(fs_but)
					{
						gpioc.pin2_reset();
						prog_data[preamp_on] = 2;
					}
					else
					{
						prog_data[preamp_on] = 0;
						gpioc.pin2_set();
					}
					break;
				case 4:
					prog_data[od_on] = 1 - fs_but;
					gpioc.pin3_reset();
					if(fs_but)
					{
						prog_data[preamp_on] = 0;
						gpioc.pin2_set();
					}
					else
					{
						prog_data[preamp_on] = 2;
						gpioc.pin2_reset();
					}
					break;
				case 5:
					prog_data[od_on] = fs_but;
					gpioc.pin3_set();
					if(fs_but)
					{
						gpioc.pin2_reset();
						prog_data[preamp_on] = 3;
					}
					else
					{
						prog_data[preamp_on] = 0;
						gpioc.pin2_set();
					}
					break;
				case 6:
					prog_data[od_on] = 1 - fs_but;
					gpioc.pin3_set();
					if(fs_but)
					{
						prog_data[preamp_on] = 0;
						gpioc.pin2_set();
					}
					else
					{
						prog_data[preamp_on] = 3;
						gpioc.pin2_reset();
					}
					break;
				case 7:
					prog_data[od_on] = fs_but;
					gpioc.pin3_reset();
					if(fs_but)
					{
						gpioc.pin2_reset();
						prog_data[preamp_on] = 2;
					}
					else
					{
						prog_data[preamp_on] = 1;
						gpioc.pin2_set();
					}
					break;
				case 8:
					prog_data[od_on] = 1 - fs_but;
					gpioc.pin3_reset();
					if(fs_but)
					{
						prog_data[preamp_on] = 1;
						gpioc.pin2_set();
					}
					else
					{
						prog_data[preamp_on] = 2;
						gpioc.pin2_reset();
					}
					break;
				case 9:
					prog_data[od_on] = fs_but;
					gpioc.pin3_set();
					if(fs_but)
					{
						gpioc.pin2_reset();
						prog_data[preamp_on] = 3;
					}
					else
					{
						prog_data[preamp_on] = 1;
						gpioc.pin2_set();
					}
					break;
				case 10:
					prog_data[od_on] = 1 - fs_but;
					gpioc.pin3_set();
					if(fs_but)
					{
						prog_data[preamp_on] = 1;
						gpioc.pin2_set();
					}
					else
					{
						prog_data[preamp_on] = 3;
						gpioc.pin2_reset();
					}
					break;
				case 11:
					prog_data[od_on] = 1;
					gpioc.pin2_reset();
					if(fs_but)
					{
						prog_data[preamp_on] = 3;
						gpioc.pin3_set();
					}
					else
					{
						prog_data[preamp_on] = 2;
						gpioc.pin3_reset();
					}
					break;
				case 12:
					prog_data[od_on] = 1;
					gpioc.pin2_reset();
					if(fs_but)
					{
						prog_data[preamp_on] = 2;
						gpioc.pin3_reset();
					}
					else
					{
						prog_data[preamp_on] = 3;
						gpioc.pin3_set();
					}
					break;
				}
				m_vol_fl = 0;
//				if(condish == men_edit)
//				{
//					if(prog_data[preamp_on] || prog_data[od_on])
//						display_task->QuadPrint(6, 2, 1);
//					else
//						display_task->QuadPrint(6, 2, 0);
//				}
//				if(condish == start_screen)
//					display_task->icon_eff(0);
//				if(condish == preamp_menu)
//					preamp_init_disp();
			}
			break;
//		case 1:
//			if(prog_data[sel_tun_on] == f_sw_sel)
//			{
//				if(condish == start_screen)
//				{
//					if(prog_data[Tun_on] == 1)
//					{
//						if(fs_but)
//							tun_init();
//					}
//					else
//					{
//						if(prog_data[Tun_on] == 2)
//						{
//							if(!fs_but)
//								tun_init();
//						}
//					}
//				}
//			}
//			break;
		case 2:
			if(prog_data[sel_cl_vol] == f_sw_sel)
			{
				if(prog_data[Cl_volum] || prog_data[Cl_volum_])
				{
					if(fs_but)
						pream_vol = (prog_data[Cl_volum_] * prog_data[Cl_volum_]) * 6.2000124000248e-5;
					else
						pream_vol = (prog_data[Cl_volum] * prog_data[Cl_volum]) * 6.2000124000248e-5;
				}
			}
			break;
		case 3:
			if(prog_data[sel_dr_vol] == f_sw_sel)
			{
				if(prog_data[Od_vol] || prog_data[Od_vol_])
				{
					if(fs_but)
						od_volume = (prog_data[Od_vol_] * prog_data[Od_vol_]) * 6.2000124000248e-5;
					else
						od_volume = (prog_data[Od_vol] * prog_data[Od_vol]) * 6.2000124000248e-5;
				}
			}
			break;
		case 4:
			if(prog_data[sel_cl_low] == f_sw_sel)
			{
				if(prog_data[Pr_low] || prog_data[Pr_low_])
				{
					int8_t temp = (int8_t) prog_data[Pr_low_] - 64;
//					if(fs_but)
//						pre_param(0, coeff_preamp, temp);
//					else
//					{
//						temp = (int8_t) prog_data[Pr_low] - 64;
//						pre_param(0, coeff_preamp, temp);
//					}
				}
			}
			break;
		case 5:
			if(prog_data[sel_cl_mid] == f_sw_sel)
			{
				if(prog_data[Pr_mid] || prog_data[Pr_mid_])
				{
					int8_t temp = (int8_t) prog_data[Pr_mid_] - 64;
//					if(fs_but)
//						pre_param(1, coeff_preamp, temp);
//					else
//					{
//						temp = (int8_t) prog_data[Pr_mid] - 64;
//						pre_param(1, coeff_preamp, temp);
//					}
				}
			}
			break;
		case 6:
			if(prog_data[sel_cl_hi] == f_sw_sel)
			{
				if(prog_data[Pr_hi] || prog_data[Pr_hi_])
				{
					int8_t temp = (int8_t) prog_data[Pr_hi_] - 64;
//					if(fs_but)
//						pre_param(2, coeff_preamp, temp);
//					else
//					{
//						temp = (int8_t) prog_data[Pr_hi] - 64;
//						pre_param(2, coeff_preamp, temp);
//					}
				}
			}
			break;
		case 7:
			if(prog_data[sel_dr_low] == f_sw_sel)
			{
				if(prog_data[Od_low] || prog_data[Od_low_])
				{
					int8_t temp = (int8_t) prog_data[Od_low_] - 64;
//					if(fs_but)
//						pre_param(0, coeff_preamp, temp);
//					else
//					{
//						temp = (int8_t) prog_data[Od_low] - 64;
//						pre_param(0, coeff_preamp, temp);
//					}
				}
			}
			break;
		case 8:
			if(prog_data[sel_dr_mid] == f_sw_sel)
			{
				if(prog_data[Od_mid] || prog_data[Od_mid_])
				{
					int8_t temp = (int8_t) prog_data[Od_mid_] - 64;
//					if(fs_but)
//						pre_param(1, coeff_preamp, temp);
//					else
//					{
//						temp = (int8_t) prog_data[Od_mid] - 64;
//						pre_param(1, coeff_preamp, temp);
//					}
				}
			}
			break;
		case 9:
			if(prog_data[sel_dr_hi] == f_sw_sel)
			{
				if(prog_data[Od_hi] || prog_data[Od_hi_])
				{
					int8_t temp = (int8_t) prog_data[Od_hi_] - 64;
//					if(fs_but)
//						pre_param(2, coeff_preamp, temp);
//					else
//					{
//						temp = (int8_t) prog_data[Od_hi] - 64;
//						pre_param(2, coeff_preamp, temp);
//					}
				}
			}
			break;
		case 10:
			if(prog_data[sel_amp] == f_sw_sel)
			{
				m_vol_fl = 1;
				while(m_vol_fl != 2)
					;
				if(prog_data[Amp] == 1)
					prog_data[amp_on] = fs_but;
				else
					prog_data[amp_on] = 1 - fs_but;
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 3, prog_data[amp_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
				m_vol_fl = 0;
			}
			break;
		case 11:
			if(prog_data[sel_amp_vol] == f_sw_sel)
			{
				if(prog_data[Amp_volum] || prog_data[Amp_volum_])
				{
					uint8_t temp = prog_data[Amp_volum] + (prog_data[Amp_volum_] - prog_data[Amp_volum]) * fs_but;
//					amp_vol = (temp * temp) * 0.001240002480005f + 1.0f;
				}
			}
			break;
		case 12:
			if(prog_data[sel_amp_sl] == f_sw_sel)
			{
				if(prog_data[Amp_slave] || prog_data[Amp_slave_])
				{
					uint8_t temp = prog_data[Amp_slave] + (prog_data[Amp_slave_] - prog_data[Amp_slave]) * fs_but;
//					amp_sla = (temp * temp * temp * temp) * 3.805575222285667e-9 + 0.01f;
				}
			}
			break;
		case 13:
			if(prog_data[sel_amp_pres] == f_sw_sel)
			{
				if(prog_data[Amp_presence] || prog_data[Amp_presence_])
				{
					uint8_t temp = prog_data[Amp_presence] + (prog_data[Amp_presence_] - prog_data[Amp_presence]) * fs_but;
//					set_shelf(temp * 31.0f / 127.0f); // set presence params, set dirty= true
				}
			}
			break;
		case 14:
			if(prog_data[sel_cabsim] == f_sw_sel)
			{
				m_vol_fl = 1;
				while(m_vol_fl != 2)
					;
				if(prog_data[Cab] == 1)
					prog_data[cab_on] = fs_but;
				else
					prog_data[cab_on] = 1 - fs_but;
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 4, prog_data[cab_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
				m_vol_fl = 0;
			}
			break;
		case 15:
			if(prog_data[sel_eq] == f_sw_sel)
			{
				m_vol_fl = 1;
				while(m_vol_fl != 2)
					;
				if(prog_data[Equa] == 1)
					prog_data[eq_on] = fs_but;
				else
					prog_data[eq_on] = 1 - fs_but;
				m_vol_fl = 0;
//				if(condish == start_screen)
//					display_task->icon_eff(0);
//				else if(condish == men_edit)
//					display_task->QuadPrint(6, 5, prog_data[eq_on]);
			}
			break;
		case 16:
			if(prog_data[sel_lopass] == f_sw_sel)
			{
				m_vol_fl = 1;
				while(m_vol_fl != 2)
					;
				if(prog_data[LPF] == 1)
					prog_data[lop_on] = fs_but;
				else
					prog_data[lop_on] = 1 - fs_but;
				m_vol_fl = 0;
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 6, prog_data[lop_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
			}
			break;
		case 17:
			if(prog_data[sel_hipass] == f_sw_sel)
			{
				m_vol_fl = 1;
				while(m_vol_fl != 2)
					;
				if(prog_data[HPF] == 1)
					prog_data[hip_on] = fs_but;
				else
					prog_data[hip_on] = 1 - fs_but;
				m_vol_fl = 0;
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 6, prog_data[hip_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
			}
			break;
		case 18:
			if(prog_data[sel_pres] == f_sw_sel)
			{
				m_vol_fl = 1;
				while(m_vol_fl != 2)
					;
				if(prog_data[Presenc] == 1)
					prog_data[pr_on] = fs_but;
				else
					prog_data[pr_on] = 1 - fs_but;
				m_vol_fl = 0;
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 6, prog_data[pr_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
			}
			break;
		case 19:
			if(prog_data[sel_eff] == f_sw_sel)
			{
				if(prog_data[FX] == 1)
					prog_data[er_on] = fs_but;
				else
					prog_data[er_on] = 1 - fs_but;
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 7, prog_data[er_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
			}
			break;
		case 20:
			if(prog_data[sel_eff_t] == f_sw_sel)
			{
				if(!prog_data[FX] && prog_data[sel_eff_t])
				{
					if(prog_data[FX_typ])
					{
						ind_clean = 1;
						while(!ind_clean)
							;
//						if(prog_data[FX_typ] == 1)
//							prog_data[fx_type] = fs_but;
//						else
//							prog_data[fx_type] = 1 - fs_but;
//						if(condish == eff_menu)
//							eff_init(0);
//						if(condish == del_menu)
//							init_edit_r();
//						else if(condish == reverb_menu)
//							delay_init(0);
//						if(cut)
//							if(condish == start_screen)
//								display_task->icon_eff(0);
						revmem_clean();
						ind_clean = 0;
					}
				}
			}
			break;
		case 21:
			if(prog_data[sel_del_v] == f_sw_sel)
			{
				if(prog_data[Del_volume] || prog_data[Del_volume_])
				{
					uint8_t temp = prog_data[Del_volume] + (prog_data[Del_volume_] - prog_data[Del_volume]) * fs_but;
//					del_in_contr = temp * 0.007874016f;
				}
			}
			break;
		case 22:
			if(prog_data[set_ear_v] == f_sw_sel)
			{
				if(prog_data[Ear_volume] || prog_data[Ear_volume_])
				{
					uint8_t temp = prog_data[Ear_volume] + (prog_data[Ear_volume_] - prog_data[Ear_volume]) * fs_but;
					ear_vol = (temp * temp) * 6.2000124000248e-5;
				}
			}
			break;
		case 23:
			if(prog_data[sel_rev_v] == f_sw_sel)
			{
				if(prog_data[Rev_volume] || prog_data[Rev_volume_])
				{
					uint8_t temp = prog_data[Rev_volume] + (prog_data[Rev_volume_] - prog_data[Rev_volume]) * fs_but;
					rever_par(0 | (temp << 8));
				}
			}
			break;
		case 24:
			if(prog_data[sel_compr] == f_sw_sel)
			{
				if(prog_data[Compres] == 1)
					prog_data[compr_on] = fs_but;
				else
					prog_data[compr_on] = 1 - fs_but;
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 1, prog_data[compr_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
			}
			break;
		case 25:
			if(prog_data[sel_ng] == f_sw_sel)
			{
				if(prog_data[Ng] == 1)
					prog_data[ga_on] = fs_but;
				else
					prog_data[ga_on] = 1 - fs_but;
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 0, prog_data[ga_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
			}
			break;
		case 26:
			if(prog_data[sel_ng_th] == f_sw_sel)
			{
				if(prog_data[Ng_th] || prog_data[Ng_th_])
				{
					uint8_t temp = prog_data[Ng_th] + (prog_data[Ng_th_] - prog_data[Ng_th]) * fs_but;

//					extern GateStage gate_pres;
//					gate_pres.gate_par(0 | (temp << 8));
				}
			}
			break;
		case 27:
			if(prog_data[sel_ph] == f_sw_sel)
			{
				switch(prog_data[Phaz])
				{
				case 1:
					prog_data[phaz_on] = fs_but;
					break;
				case 2:
					prog_data[phaz_on] = 1 - fs_but;
					break;
				case 3:
					if(fs_but)
						prog_data[phaz_on] = 2;
					else
						prog_data[phaz_on] = 0;
					break;
				case 4:
					if(fs_but)
						prog_data[phaz_on] = 0;
					else
						prog_data[phaz_on] = 2;
					break;
				}
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 2, prog_data[phaz_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
			}
			break;
		case 28:
			if(prog_data[sel_fl] == f_sw_sel)
			{
				switch(prog_data[Flang])
				{
				case 1:
					prog_data[flan_on] = fs_but;
					break;
				case 2:
					prog_data[flan_on] = 1 - fs_but;
					break;
				case 3:
					if(fs_but)
						prog_data[flan_on] = 2;
					else
						prog_data[flan_on] = 0;
					break;
				case 4:
					if(fs_but)
						prog_data[flan_on] = 0;
					else
						prog_data[flan_on] = 2;
					break;
				}
//				if(condish == men_edit)
//					display_task->QuadPrint(6, 3, prog_data[flan_on]);
//				else if(condish == start_screen)
//					display_task->icon_eff(0);
			}
			break;
		case 29:
			if(prog_data[sel_preamp_mod_] == f_sw_sel)
			{
//				switch(prog_data[reamp_mod_])
//				{
//				case 1:
//					if(!fs_but)
//					{
//						dist.clip_LPF(8000.0f, 0);
//						dist.clip_LPF(8000.0f, 1);
//						dist.clip_HPF(120.0f, 0);
//						dist.clip_HPF(120.0f, 1);
//					}
//					else
//					{
//						dist.clip_LPF(4000.0f, 0);
//						dist.clip_LPF(4000.0f, 1);
//						dist.clip_HPF(20.0f, 0);
//						dist.clip_HPF(20.0f, 1);
//					}
//					break;
//				case 2:
//					if(!fs_but)
//					{
//						dist.clip_LPF(8000.0f, 0);
//						dist.clip_LPF(8000.0f, 1);
//						dist.clip_HPF(120.0f, 0);
//						dist.clip_HPF(120.0f, 1);
//					}
//					else
//					{
//						dist.clip_LPF(3000.0f, 0);
//						dist.clip_LPF(3000.0f, 1);
//						dist.clip_HPF(20.0f, 0);
//						dist.clip_HPF(20.0f, 1);
//					}
//					break;
//				case 3:
//					if(!fs_but)
//					{
//						dist.clip_LPF(4000.0f, 0);
//						dist.clip_LPF(4000.0f, 1);
//						dist.clip_HPF(20.0f, 0);
//						dist.clip_HPF(20.0f, 1);
//					}
//					else
//					{
//						dist.clip_LPF(8000.0f, 0);
//						dist.clip_LPF(8000.0f, 1);
//						dist.clip_HPF(120.0f, 0);
//						dist.clip_HPF(120.0f, 1);
//					}
//					break;
//				case 4:
//					if(!fs_but)
//					{
//						dist.clip_LPF(3000.0f, 0);
//						dist.clip_LPF(3000.0f, 1);
//						dist.clip_HPF(20.0f, 0);
//						dist.clip_HPF(20.0f, 1);
//					}
//					else
//					{
//						dist.clip_LPF(8000.0f, 0);
//						dist.clip_LPF(8000.0f, 1);
//						dist.clip_HPF(120.0f, 0);
//						dist.clip_HPF(120.0f, 1);
//					}
//					break;
//				case 5:
//					if(!fs_but)
//					{
//						dist.clip_LPF(4000.0f, 0);
//						dist.clip_LPF(4000.0f, 1);
//						dist.clip_HPF(20.0f, 0);
//						dist.clip_HPF(20.0f, 1);
//					}
//					else
//					{
//						dist.clip_LPF(3000.0f, 0);
//						dist.clip_LPF(3000.0f, 1);
//						dist.clip_HPF(20.0f, 0);
//						dist.clip_HPF(20.0f, 1);
//					}
//					break;
//				case 6:
//					if(!fs_but)
//					{
//						dist.clip_LPF(3000.0f, 0);
//						dist.clip_LPF(3000.0f, 1);
//						dist.clip_HPF(20.0f, 0);
//						dist.clip_HPF(20.0f, 1);
//					}
//					else
//					{
//						dist.clip_LPF(4000.0f, 0);
//						dist.clip_LPF(4000.0f, 1);
//						dist.clip_HPF(20.0f, 0);
//						dist.clip_HPF(20.0f, 1);
//					}
//					break;
//				}
			}
			break;
		case 30:
			if(prog_data[sel_lid_gain] == f_sw_sel)
			{
				if(prog_data[Lid_gain] || prog_data[Lid_gain_])
				{
					uint8_t temp = prog_data[Lid_gain] + (prog_data[Lid_gain_] - prog_data[Lid_gain]) * fs_but;
					pr_ga = (temp * temp) * 0.001240002480005f + 1.0f;
				}
			}
			break;
		case 31:
			if(prog_data[sel_cr_gain] == f_sw_sel)
			{
				if(prog_data[Cranch_gain] || prog_data[Cranch_gain_])
				{
					uint8_t temp = prog_data[Cranch_gain] + (prog_data[Cranch_gain_] - prog_data[Cranch_gain]) * fs_but;
					pr_ga = (temp * temp) * 0.001240002480005f + 1.0f;
				}
			}
			break;
		case 32:
			if(prog_data[sel_cl_gain] == f_sw_sel)
			{
				if(prog_data[Preampgain] || prog_data[Preampgain_])
				{
					uint8_t temp = prog_data[Preampgain] + (prog_data[Preampgain_] - prog_data[Preampgain]) * fs_but;
					pr_ga = (temp * temp) * 0.001240002480005f + 1.0f;
				}
			}
			break;
		case 33:
			if(prog_data[sel_lid_vol] == f_sw_sel)
			{
				if(prog_data[Lid_vol] || prog_data[Lid_vol_])
				{
					if(fs_but)
						od_volume = (prog_data[Lid_vol_] * prog_data[Lid_vol_]) * 6.2000124000248e-5;
					else
						od_volume = (prog_data[Lid_vol] * prog_data[Lid_vol]) * 6.2000124000248e-5;
				}
			}
			break;
		case 34:
			if(prog_data[sel_lid_low] == f_sw_sel)
			{
				if(prog_data[Lid_low] || prog_data[Lid_low_])
				{
					int8_t temp = (int8_t) prog_data[Lid_low_] - 64;
//					if(fs_but)
//						pre_param(0, coeff_preamp, temp);
//					else
//					{
//						temp = (int8_t) prog_data[Lid_low] - 64;
//						pre_param(0, coeff_preamp, temp);
//					}
				}
			}
			break;
		case 35:
			if(prog_data[sel_lid_mid] == f_sw_sel)
			{
				if(prog_data[Lid_mid] || prog_data[Lid_mid_])
				{
					int8_t temp = (int8_t) prog_data[Lid_mid_] - 64;
//					if(fs_but)
//						pre_param(1, coeff_preamp, temp);
//					else
//					{
//						temp = (int8_t) prog_data[Lid_mid] - 64;
//						pre_param(1, coeff_preamp, temp);
//					}
				}
			}
			break;
		case 36:
			if(prog_data[sel_lid_hig] == f_sw_sel)
			{
				if(prog_data[Lid_hig] || prog_data[Lid_hig_])
				{
					int8_t temp = (int8_t) prog_data[Lid_hig_] - 64;
//					if(fs_but)
//						pre_param(2, coeff_preamp, temp);
//					else
//					{
//						temp = (int8_t) prog_data[Lid_hig] - 64;
//						pre_param(2, coeff_preamp, temp);
//					}
				}
			}
			break;
		case 37:
			if(prog_data[sel_tu] == f_sw_sel)
			{
//				m_vol_fl = 1;
//				while(m_vol_fl != 2)
//					;
//				ind_clean = 1;
//				while(!ind_clean1)
//					;
//				tuner_use = 1;
//				proc_run = 0;
//				ind_clean = 1;
//				display_task->TunInit();
//				prog_data_t[1] = prog_data[compr_on];
//				prog_data[compr_on] = 1;

//				extern CompressorStage compr;
//				compr.comp_par(1 | 50 << 8);
//				compr.comp_par(2 | 30 << 8);
//				p_vol = 0.0f;
//				m_vol_fl = 0;
//				condish = tuner;
				return true;
			}
			break;
		}
	}
//	f_sw_sel = 7;
//	foot_sw_dub_short = 0;
	return false;
}
