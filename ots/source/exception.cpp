//////////////////////////////////////////////////////////////////////
// OpenTibia - an opensource roleplaying game
//////////////////////////////////////////////////////////////////////
// Exception Handler class
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software Foundation,
// Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
//////////////////////////////////////////////////////////////////////

#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <ctime>
#include <stdlib.h> 
#include <map>

#include "otsystem.h"
#include "exception.h"


unsigned long max_off;
unsigned long min_off;
FunctionMap functionMap;
bool maploaded = false;
OTSYS_THREAD_LOCKVAR maploadlock;


#ifdef __GNUC__
#define COMPILER_STRING  "gcc " __VERSION__
#else
#define COMPILER_STRING  ""
#endif

#define COMPILATION_DATE  __DATE__ " " __TIME__

ExceptionHandler::ExceptionHandler(){
	installed = false;
	chain = SEHChain();
}

ExceptionHandler::~ExceptionHandler(){
	if(installed ==true)
		RemoveHandler();
}

bool ExceptionHandler::InstallHandler(){
	installed = true;
	return true;
}


bool ExceptionHandler::RemoveHandler(){
	if(installed == false)
		return false;
	installed = false;
	return true;
}


#ifdef __GNUC__
bool ExceptionHandler::LoadMap(){
	if(maploaded == true){
		return false;
	}
	installed = false;
	//load map file if exists
	std::string line;
	std::ifstream input("otserv.map");
	min_off = 0xFFFFFF;
	max_off = 0;
	long n = 0;
    if (input.fail()){
		std::cout << "Failed loading symbols. otserv.map not found. " << std::endl;
		std::cout << "Go to http://otfans.net/index.php?showtopic=1716 for more info." << std::endl;
		system("pause");
		exit(1);
        return false;
	}
    //read until found .text           0x00401000
    while (getline(input,line,'\n')) {
		if(line.substr(0,5) == ".text")
			break;
	}
     
	if(input.eof()){
		return false;
	}
	
	std::string tofind = "0x";
    std::string space = " ";
    std::string lib = ".a(";
    while (getline(input,line,'\n')) {
		std::string::size_type pos = line.find(lib,0);
		if(pos != std::string::npos)
			break;	//not load libs
		pos = line.find(tofind,0);
        if(pos != std::string::npos){
			//read hex offset
			std::string hexnumber = line.substr(pos,10);
			char *pEnd;
			unsigned long offset = strtol(hexnumber.c_str(),&pEnd,0);
			if(offset){
				//read function name
				std::string::size_type pos2 = line.find_first_not_of(space,pos+10);
				if(line[pos2] == '0' && line[pos2+1] == 'x')
					continue;
				std::string *savestring = new std::string;
				*savestring = line.substr(pos2,line.size() - pos2);
				functionMap[offset] = *savestring;
				if(offset > max_off)
					max_off = offset;
				if(offset < min_off)
					min_off = offset;
				n++;
			}
		}
    }
    // close file
    input.close();
	//std::cout << "Loaded " << n << " stack symbols" <<std::endl;
	maploaded = true;
	return true;
}
#else
bool ExceptionHandler::LoadMap(){
	return true;
};
#endif //__GNUC__
