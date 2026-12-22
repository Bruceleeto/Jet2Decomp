/* JSRF Decompilation: JSRF/Jet2.cpp
Main function.
*/


#include <stddef.h>
#include "Event/Action.hpp"


extern CActMan * g_lpActMan;


// Address: 0x0006F9E0
// Status: matching
int main(void) {
	g_lpActMan = new CActMan(NULL, 0);
	g_lpActMan->Init();
	g_lpActMan->Idle();
	delete g_lpActMan;
}
