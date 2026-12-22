/* JSRF Decompilation: JSRF/Files/PlayerFileLoaders.hpp
Types of the object at 0x00031450-0x0003317F: the loaders for the player files
(the current players and one player) of FileManager.

FileManager (FileManager.hpp) declares the methods and members.
*/

#ifndef PLAYERFILELOADERS_HPP
#define PLAYERFILELOADERS_HPP

#include "FileManager.hpp"
#include "../Mission/CWeightedProgress_MAYBE.hpp" // CLayeredProgress_MAYBE
#include "../Mission/RacePathManager.hpp" // CSkinProgress

// The blocks of the first and the fourth section of an animations file
// The steps of the read of a player, in nextCurrentCharReadSwitch.
enum eREADPLAYERPROGRESS : int {
	eREADPLAYERPROGRESS_CHECKSHAREDANIMS = 0,
	eREADPLAYERPROGRESS_READSHAREDANIMS = 1,
	eREADPLAYERPROGRESS_PARSESHAREDANIMS = 2,
	eREADPLAYERPROGRESS_READBIN = 3,
	eREADPLAYERPROGRESS_PARSEBIN = 4,
	eREADPLAYERPROGRESS_READDAT = 5,
	eREADPLAYERPROGRESS_PARSEDAT = 6,
	eREADPLAYERPROGRESS_ADDTOLINKEDLIST = 7,
	eREADPLAYERPROGRESS_READPCMN = 8,
	eREADPLAYERPROGRESS_PARSEPCMN = 9,
	eREADPLAYERPROGRESS_READPV = 10,
	eREADPLAYERPROGRESS_PARSEPV = 11,
	eREADPLAYERPROGRESS_DONE = 12,
	eREADPLAYERPROGRESS_TOOMANYPLAYERS = 13
};

struct PlayerAnimsBlock {
	BYTE pad_0x000[0xB40];
	UINT dataOffset_MAYBE; // offset from the block, relocated to a pointer
};
struct PlayerAnimsTableEntry {
	UINT offset; // 0x00, from the table, relocated to a pointer
	UINT pad_0x04[3];
};
struct PlayerAnimsTable {
	BYTE                      pad_0x000[0x904];
	PlayerAnimsTableEntry entries[30]; // 0x904
	BYTE                      pad_0xAE4[0xAF0 - 0xAE4];
	UINT                      count;       // 0xAF0
};

// A player's animations (0x550 bytes),
// shared by the players of one size class; counted in references.
struct LoadedSharedAnims {
	UINT                id;                // 0x00, SharedAnimsId
	int                 refCount;          // 0x04
	void *              buf;               // 0x08, D:\Media\Player\<size>.bin
	void *              entries[0x149];   // 0x0C, relocated entries of the second section
	PlayerAnimsBlock * block;      // 0x530, first section
	PlayerAnimsTable * table;      // 0x534, fourth section
	void *              motions[4];      // 0x538, third section
	LoadedSharedAnims ** ptrToNextOfPrev;  // 0x548
	LoadedSharedAnims *  next;             // 0x54C
};

// A loaded player (0x660 bytes): the
// contents of the player's .bin and .dat
struct LoadedCharacter {
	UINT                 current;          // 0x00, set for the players of the slots (freed when not requested)
	UINT                 requested;        // 0x04, set by the initializer of a player
	UINT                 charId;           // 0x08
	BOOL                 hasAnims;         // 0x0C, holds a reference to the shared animations
	UINT                 animsId;          // 0x10, SharedAnimsId
	BOOL                 hasCommonSounds;  // 0x14, counted in FileManager::commonSoundUsers
	BOOL                 hasPlayerSounds;  // 0x18, counted in FileManager::playerSoundUsers[charId]
	UINT                 pvFileId;         // 0x1C
	DWORD                textureKey;       // 0x20
	DWORD                textureKeys[10];  // 0x24
	UINT                 textureCount;     // 0x4C
	void *               section0Copies[13];     // 0x50, copies of the first .dat section
	CLayeredProgress_MAYBE *       models[13];       // 0x84, built from the second .dat section
	void *               section2Copy;         // 0xB8
	CGizaProgress_MAYBE *       section3Model;         // 0xBC
	void *               section4Copy;         // 0xC0
	CSkinProgress *       section5Model;         // 0xC4
	void *               section6Copies[10];     // 0xC8
	CLayeredProgress_MAYBE *       section7Models[10];     // 0xF0
	void *               binBuf;           // 0x118, D:\Media\Player\<name>.bin
	void *               binEntries[0x149]; // 0x11C, relocated entries of the second .bin section
	void *               binBlock;        // 0x640
	void *               binTable;        // 0x644
	void *               binMotions[4];     // 0x648
	LoadedCharacter **   ptrToNextOfPrev;  // 0x658
	LoadedCharacter *    next;             // 0x65C
};

#endif
