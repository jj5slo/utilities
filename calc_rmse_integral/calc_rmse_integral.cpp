/*
 * calc_rmse_integral.cpp
 * 温度同定結果、msis、auraからRMSE（いまほしいやつ）を計算する
 * RMSEは線形補間と数値積分で求める
 * 積分は中点則で行う
 */

#include <iostream>
#include <cmath>
#include <algorithm>

#include "readwrite.h"
#include "linear_interpolation.h"

// constexpr double threshold = 0.1;/* km */

int main(int argc, char* argv[]){
	if(argc != 6){
		std::cerr << "Usage ./calc_rmse TEMP.dat MSIS.dat AURA.dat TOPaltitude BOTTOMaltitude" << std::endl;
		return 1;
	}
	const std::string tempfile = std::string(argv[1]);
	const std::string msisfile = std::string(argv[2]);
	const std::string aurafile = std::string(argv[3]);
	const double      topheight    = std::stod(argv[4]);
	const double      bottomheight = std::stod(argv[5]);
	
	const double      heightrange = topheight - bottomheight;
	if(heightrange <= 0){
		std::cerr << "altitude values invalid!" << std::endl;
		return 1;
	}

	/* 読み込み */
	int temp_Nlines   = 0;
	int temp_Ncolumns = 0;
	int msis_Nlines   = 0;
	int msis_Ncolumns = 0;
	std::string header = "";
	double** tempdata = readwrite::read_data(tempfile, header, temp_Nlines, temp_Ncolumns);
	double** msisdata = readwrite::read_data(msisfile, header, msis_Nlines, msis_Ncolumns);
	int aura_Nlines   = 0;
	int aura_Ncolumns = 0;
	double** auradata = readwrite::read_data(aurafile, header, aura_Nlines, aura_Ncolumns);
	double** tempdata_temp = new double* [2];
	tempdata_temp[0] = tempdata[0];
	tempdata_temp[1] = tempdata[2];
	double** msisdata_temp = new double* [2];
	msisdata_temp[0] = msisdata[0];
	msisdata_temp[1] = msisdata[2];
	double** auradata_temp = new double* [2];
	auradata_temp[0] = auradata[2];
	auradata_temp[1] = auradata[3];

	/* 高度のチェック */
	std::pair temp_minmax = std::minmax_element(tempdata_temp[0], tempdata_temp[0]+temp_Nlines);
	std::pair msis_minmax = std::minmax_element(msisdata_temp[0], msisdata_temp[0]+msis_Nlines);
	std::pair aura_minmax = std::minmax_element(auradata_temp[0], auradata_temp[0]+aura_Nlines);
	if(
		bottomheight < *temp_minmax.first ||
		*temp_minmax.second < topheight ||
		bottomheight < *msis_minmax.first ||
		*msis_minmax.second < topheight ||
		bottomheight < *aura_minmax.first ||
		*aura_minmax.second < topheight
	){
		std::cerr << "Height range is invalid!" << std::endl;
		std::cerr << "temp: " << *temp_minmax.first << ", " << *temp_minmax.second << std::endl;
		std::cerr << "msis: " << *msis_minmax.first << ", " << *msis_minmax.second << std::endl;
		std::cerr << "aura: " << *aura_minmax.first << ", " << *aura_minmax.second << std::endl;
		return 1;
	}

	/* 10 m 以下の 間隔で数値積分 */
	constexpr double dz_max = 0.01;/* km */
	const int Nintervals = static_cast<int>(std::ceil(heightrange / dz_max));
//	const int Npoints    = Nintervals + 1;
	const double dz      = heightrange / Nintervals;
	
	double RMSE_temp_aura = 0.0;
	double RMSE_temp_msis = 0.0;
	double RMSE_aura_msis = 0.0;
	for(int i=0; i<Nintervals; ++i){
		const double height = bottomheight + ((double)i+0.5)*dz;
		
		/* 各プロファイルを線形補間 */
		const double T_temp = linear_interpolation(tempdata_temp, temp_Nlines, height);
		const double T_msis = linear_interpolation(msisdata_temp, msis_Nlines, height);
		const double T_aura = linear_interpolation(auradata_temp, aura_Nlines, height);
		if(!std::isfinite(T_temp) || 
		   !std::isfinite(T_msis) || 
		   !std::isfinite(T_aura)
		){
			std::cerr << "Invalid temperature at " << height << " km" << std::endl;
			return 1;
		}

		/* 温度差 */
		const double d_temp_aura = T_temp - T_aura;
		const double d_temp_msis = T_temp - T_msis;
		const double d_aura_msis = T_aura - T_msis;

		/* 温度差の2乗を積算 */
		RMSE_temp_aura += d_temp_aura * d_temp_aura * dz;
		RMSE_temp_msis += d_temp_msis * d_temp_msis * dz;
		RMSE_aura_msis += d_aura_msis * d_aura_msis * dz;
	}

	/* 高度範囲で割って（平均）平方根 */
	RMSE_temp_aura = std::sqrt(RMSE_temp_aura / heightrange);
	RMSE_temp_msis = std::sqrt(RMSE_temp_msis / heightrange);
	RMSE_aura_msis = std::sqrt(RMSE_aura_msis / heightrange);

	double** rmse_result = new double* [3];
	for(int i=0; i<3; ++i){
		rmse_result[i] = new double [1];
	}

	rmse_result[0][0] = RMSE_temp_aura;
	rmse_result[1][0] = RMSE_temp_msis;
	rmse_result[2][0] = RMSE_aura_msis;

	/* 保存 */
	// readwrite::save_data(tempfile+"_gathered_temp.dat", "# altitude retrieved msis aura\n", heightrange, 4, gathered_temperature);
	readwrite::save_data(
		tempfile+"_RMSE_integrated.dat",
		"# altitude "+std::to_string(topheight)+" to "+std::to_string(bottomheight)+
		"\n# dz = "+std::to_string(dz)+", Nintervals = "+std::to_string(Nintervals)+
		"\n#temp_aura temp_msis aura_msis\n"
		, 1, 3, rmse_result
	);
	
	delete[] tempdata_temp;
	delete[] msisdata_temp;
	delete[] auradata_temp;
	AndoLab::deallocate_memory2d(tempdata);
	AndoLab::deallocate_memory2d(msisdata);
	AndoLab::deallocate_memory2d(auradata);
	// for(int i=0; i<4; ++i){
	// 	delete[] gathered_temperature[i];
	// }
	// delete[] gathered_temperature;
	delete[] rmse_result[0];
	delete[] rmse_result[1];
	delete[] rmse_result[2];
	delete[] rmse_result;

	return 0;
}
