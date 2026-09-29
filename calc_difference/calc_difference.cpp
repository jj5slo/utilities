/*
 * calc_difference.cpp
 * 温度同定結果(2種類), aura からそれらの差を計算する
 *
 */

#include <iostream>
#include <cmath>

#include "readwrite.h"
#include "linear_interpolation.h"

constexpr double threshold = 0.1;/* km */

int main(int argc, char* argv[]){
	std::string tempfile = "";
	std::string origfile = "";
	std::string aurafile = "";
	if(argc == 4){
		tempfile = std::string(argv[1]);
		origfile = std::string(argv[2]);
		aurafile = std::string(argv[3]);
	}else{
		std::cerr << "Usage ./calc_difference TEMP.dat TEMP_orig.dat AURA.dat" << std::endl;
		return 1;
	}

	/* 読み込み */
	int Nlines   = 0;
	int Ncolumns = 0;
	std::string header = "";
	double** tempdata = readwrite::read_data(tempfile, header, Nlines, Ncolumns);
	double** origdata = readwrite::read_fixed_data(origfile, header, Nlines, Ncolumns);
	int aura_Nlines   = 0;
	int aura_Ncolumns = 0;
	double** auradata = readwrite::read_data(aurafile, header, aura_Nlines, aura_Ncolumns);
	double** auradata_temp = new double* [2];
	auradata_temp[0] = auradata[2];
	auradata_temp[1] = auradata[3];

	/* 温度を集積 */
	double** gathered_temperature = new double* [4];
	for(int i=0; i<4; ++i){
		gathered_temperature[i] = new double[Nlines];
	}
	for(int i=0; i<Nlines; ++i){
		gathered_temperature[0][i] = tempdata[0][i];
		gathered_temperature[1][i] = 0.0;/* retrieved */
		gathered_temperature[2][i] = 0.0;/* orig */
		gathered_temperature[3][i] = 0.0;/* aura */
	}

	for(int i=0; i<Nlines; ++i){
		// for(int j=0; j<Nlines; ++j){
		// 	if(std::abs(tempdata[0][j] - gathered_temperature[0][i]) < threshold){
		// 		gathered_temperature[1][i] = tempdata[2][j];
		// 		break;
		// 	}
		// }
		// for(int j=0; j<Nlines; ++j){
		// 	if(std::abs(origdata[0][j] - gathered_temperature[0][i]) < threshold){
		// 		gathered_temperature[2][i] = origdata[2][j];
		// 		break;
		// 	}
		// }
		gathered_temperature[1][i] = tempdata[2][i];
		gathered_temperature[2][i] = origdata[2][i];
		gathered_temperature[3][i] = linear_interpolation(auradata_temp, aura_Nlines, gathered_temperature[0][i]);
	}

	/* 差分を計算 */
	double** differences = new double* [3];
	differences[0] = gathered_temperature[0];
	differences[1] = new double[Nlines];
	differences[2] = new double[Nlines];
	for(int i=0; i<Nlines; ++i){
		differences[1][i] = gathered_temperature[1][i] - gathered_temperature[2][i];/* - orig */
		differences[2][i] = gathered_temperature[1][i] - gathered_temperature[3][i];/* - aura */
	}

	/* 保存 */
	readwrite::save_data(tempfile+"_gathered_temp_orig_aura.dat", "# altitude retrieved orig aura\n", Nlines, 4, gathered_temperature);
	readwrite::save_data(tempfile+"_differences.dat", "#altitude temp_orig temp_aura\n", Nlines, 3, differences);

	
	delete[] auradata_temp;
	AndoLab::deallocate_memory2d(tempdata);
	AndoLab::deallocate_memory2d(origdata);
	AndoLab::deallocate_memory2d(auradata);
	delete[] differences[1];
	delete[] differences[2];
	delete[] differences;
	for(int i=0; i<4; ++i){
		delete[] gathered_temperature[i];
	}
	delete[] gathered_temperature;
	return 0;
}
