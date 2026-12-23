/*
 * calc_mean_temp_integral.cpp
 * 温度同定結果、msis、aura の高度範囲内の平均気温
 * 線形補間と数値積分で求める
 * 積分は中点則で行う
 */

#include <iostream>
#include <cmath>
#include <algorithm>

#include "readwrite.h"
#include "linear_interpolation.h"

// constexpr double threshold = 0.1;/* km */

int main(int argc, char* argv[]){
	if(argc != 5){
		std::cerr << "Usage ./calc_mean_temp_integral TEMP.dat MSIS.dat TOPaltitude BOTTOMaltitude" << std::endl;
		return 1;
	}
	const std::string tempfile = std::string(argv[1]);
	const std::string msisfile = std::string(argv[2]);
	const double      topheight    = std::stod(argv[3]);
	const double      bottomheight = std::stod(argv[4]);
	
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
	double** tempdata_temp = new double* [2];
	tempdata_temp[0] = tempdata[0];
	tempdata_temp[1] = tempdata[2];
	double** msisdata_temp = new double* [2];
	msisdata_temp[0] = msisdata[0];
	msisdata_temp[1] = msisdata[2];

	/* 高度のチェック */
	std::pair temp_minmax = std::minmax_element(tempdata_temp[0], tempdata_temp[0]+temp_Nlines);
	std::pair msis_minmax = std::minmax_element(msisdata_temp[0], msisdata_temp[0]+msis_Nlines);
	if(
		bottomheight < *temp_minmax.first ||
		*temp_minmax.second < topheight ||
		bottomheight < *msis_minmax.first ||
		*msis_minmax.second < topheight
	){
		std::cerr << "Height range is invalid!" << std::endl;
		std::cerr << "temp: " << *temp_minmax.first << ", " << *temp_minmax.second << std::endl;
		std::cerr << "msis: " << *msis_minmax.first << ", " << *msis_minmax.second << std::endl;
		return 1;
	}

	/* 10 m 以下の 間隔で数値積分 */
	constexpr double dz_max = 0.01;/* km */
	const int Nintervals = static_cast<int>(std::ceil(heightrange / dz_max));
//	const int Npoints    = Nintervals + 1;
	const double dz      = heightrange / Nintervals;
	
	double mean_temp = 0.0;
	double mean_msis = 0.0;
	for(int i=0; i<Nintervals; ++i){
		const double height = bottomheight + ((double)i+0.5)*dz;
		
		/* 各プロファイルを線形補間 */
		const double T_temp = linear_interpolation(tempdata_temp, temp_Nlines, height);
		const double T_msis = linear_interpolation(msisdata_temp, msis_Nlines, height);
		if(!std::isfinite(T_temp) || 
		   !std::isfinite(T_msis)
		){
			std::cerr << "Invalid temperature at " << height << " km" << std::endl;
			return 1;
		}
		
		mean_temp += T_temp * dz;
		mean_msis += T_msis * dz;
	}

	/* 割り算 */
	mean_temp = mean_temp / heightrange;
	mean_msis = mean_msis / heightrange;

	double temp_result[1] = {mean_temp};
	double msis_result[1] = {mean_msis};
	double* result[2] = {temp_result, msis_result};

	/* 保存 */
	readwrite::save_data(
		tempfile+"_mean_temp_integrated.dat",
		"# altitude "+std::to_string(topheight)+" to "+std::to_string(bottomheight)+
		"\n# dz = "+std::to_string(dz)+", Nintervals = "+std::to_string(Nintervals)+
		"\n#retrieved msis\n"
		, 1, 2, result
	);
	
	delete[] tempdata_temp;
	delete[] msisdata_temp;
	AndoLab::deallocate_memory2d(tempdata);
	AndoLab::deallocate_memory2d(msisdata);
	
	return 0;
}
