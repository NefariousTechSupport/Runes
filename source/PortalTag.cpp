/*
	File:
		PortalTag.cpp

	Description:
		Data structures for the figures and a class for interfacing with figures.
*/

#include "PortalTag.hpp"
#include "toydata.hpp"
#include "Constants.hpp"
#include "EElementType.hpp"
#include "RunesDebug.hpp"

#include <iostream>
#include <array>
#include <cstring>
#include "3rd_party/crc.h"

// Helper macro for dealing with 24 bit ints
#define to24(low, high) ((uint32_t)(low) + ((uint32_t)(high) << 16))

// Helper macro for dealing with bitmasks
#define bitsToMask(bits) (0xFFFFFFFFFFFFFFFF >> (64 - (bits)))



//=============================================================================
// PortalTag: Constructor.
//=============================================================================
Runes::PortalTag::PortalTag()
: _tagHeader({})
, _tagData({})
, _rfidTag(nullptr)
, _serial(0)
, _toyType(kTfbSpyroTag_ToyType_MIN)
, _subType(0)
, _exp(0)
, _coins(0)
, _cumulativeTime(0)
, _platformUse(0)
, _heroics(0)
, _hatType(kTfbSpyroTag_Hat_NONE)
, _trinketType(kTfbSpyroTag_Trinket_NONE)
, _firstUsed({})
, _recentlyUsed({})
, _heroPoints(0)
, _ownerCount(0)
, _ownerId()
, _giantsQuests()
, _swapforceQuests()
, _upgrades(0)
, _elementCollectionCounts()
, _elementCollection(0)
, _accoladeRanks()
, _webCode()
, _nickname()
, _tagHeaderStored(false)
, _tagDataStored(false)
, _tagMagicMomentStored(false)
, _tagRemainingDataStored(false)
, _area0regionIndex(0)
, _area1regionIndex(0)
{
}


//=============================================================================
// ~PortalTag: Destructor.
//=============================================================================
Runes::PortalTag::~PortalTag()
{
	if (_rfidTag)
	{
		delete _rfidTag;
	}
}


//=============================================================================
// DecodeSubtype: Takes an input variant ID and decomposes it into its
// individual parts.
//=============================================================================
void Runes::PortalTag::DecodeSubtype(uint16_t varId, ESkylandersGame* esg, bool* fullAltDeco, bool* reposeFlag, bool* lightcore, kTfbSpyroTag_DecoID* decoId)
{
	*esg = (ESkylandersGame)((varId >> 12) & 0xF);
	*reposeFlag = (varId >> 11) & 1;
	*fullAltDeco = (varId >> 10) & 1;
	*lightcore = (varId >> 9) & 1;
	*decoId = (kTfbSpyroTag_DecoID)(varId & 0xFF);
}



//=============================================================================
// DecodeSubtype: Takes this instance's variant id and decomposes it into its
// individual parts.
//=============================================================================
void Runes::PortalTag::DecodeSubtype(ESkylandersGame* esg, bool* fullAltDeco, bool* reposeFlag, bool* lightcore, kTfbSpyroTag_DecoID* decoId)
{
	DecodeSubtype(this->_tagHeader._subType, esg, fullAltDeco, reposeFlag, lightcore, decoId);
}



//=============================================================================
// DebugPrintHeader: Prints information from the PortalTagHeader
//=============================================================================
void Runes::PortalTag::DebugPrintHeader()
{
	ESkylandersGame esg;
	bool fullAltDeco, reposeFlag, lightcore;
	kTfbSpyroTag_DecoID decoId;
	DecodeSubtype(&esg, &fullAltDeco, &reposeFlag, &lightcore, &decoId);
	Runes::ToyDataManager* toyMan = Runes::ToyDataManager::getInstance();
	Runes::FigureToyData* toyData = toyMan->LookupCharacter(this->_tagHeader._toyType);
	Runes::VariantIdentifier* varData = toyData->LookupVariant(this->_tagHeader._subType);

	printf("_serial: %08X\n", this->_tagHeader._serial);
	printf("_toyType: %04X\n", this->_tagHeader._toyType);
	printf("_toyName: %s\n", toyData->_toyName.get().c_str());
	printf("_subType:\n\t_yearCode: %d\n\t_fullAltDeco: %hhu\n\t_reposeFlag: %hhu\n\t_lightcore: %hhu\n\t_decoId: %02X\n\t_variantText: %s\n\t_toyName: %s\n", esg, fullAltDeco, reposeFlag, lightcore, decoId, (varData ? varData->_variantText.get().c_str() : "N/A"), (varData ? varData->_toyName.get().c_str() : "N/A"));
	printf("_tradingCardId: %016llX\n", this->_tagHeader._tradingCardId);
	printf("_webCode: %s\n", this->_webCode);
}



//=============================================================================
// DebugSaveTagData: Dumps the raw tagdata struct into a file
//=============================================================================
void Runes::PortalTag::DebugSaveTagData()
{
	std::string fileName(Runes::ToyDataManager::getInstance()->LookupCharacter(this->_toyType)->_toyName.get());
	fileName += ".dat";

	FILE* f = nullptr;
	errno_t error = fopen_s(&f, fileName.c_str(), "wb");
	RUNES_ASSERT(error == 0, "failed to open file");

	fwrite(&this->_tagData, 1, sizeof(Runes::PortalTagData), f);
	fflush(f);
	fclose(f);
}



//=============================================================================
// StoreHeader: Takes information from the figure tag header and reads it into
// this instance
//=============================================================================
void Runes::PortalTag::StoreHeader()
{
	this->_rfidTag->CopyBlocks(&this->_tagHeader, 0, 2);

	this->_serial = this->_tagHeader._serial;
	this->_toyType = this->_tagHeader._toyType;
	this->_subType = this->_tagHeader._subType;

	//Web code

	//basically 0->9, A->Z except not 0, 1, or any vowels
	const char* webCodeTable = "23456789BCDFGHJKLMNPQRSTVWXYZ";

	uint64_t tradingCardId = this->_tagHeader._tradingCardId;

	//420707233300200 is 29^10-1
	if(tradingCardId < 420707233300200 && tradingCardId != 0)
	{
		for(int i = 0; i < 10; i++, tradingCardId /= 29)
		{
			uint8_t index = tradingCardId % 29;
			this->_webCode[10 - (i + (i / 5))] = webCodeTable[index];
		}
		//Add the hyphen and a null byte
		this->_webCode[5] = '-';
		this->_webCode[11] = '\0';
	}
}



//=============================================================================
// StoreTagData: Determines which data regions are up to date and reads from them
//=============================================================================
void Runes::PortalTag::StoreTagData()
{
	if(!this->_tagDataStored)
	{
		this->_area0regionIndex = this->_rfidTag->DetermineActiveDataRegion0();
		this->_area1regionIndex = this->_rfidTag->DetermineActiveDataRegion1();

		this->_rfidTag->CopyBlocks(((uint8_t*)&this->_tagData) + 0x00, this->_area0regionIndex ? 0x24 : 0x08, 0x7);
		this->_rfidTag->CopyBlocks(((uint8_t*)&this->_tagData) + 0x70, this->_area1regionIndex ? 0x2D : 0x11, 0x4);
		this->_tagDataStored = true;
	}
}



//=============================================================================
// StoreMagicMoment: Reads the magic moment data from the tag, i.e. the data
// needed to show the character in the magic moment
//=============================================================================
void Runes::PortalTag::StoreMagicMoment()
{
	this->StoreTagData();

	this->_tagMagicMomentStored = true;
	this->_exp = to24(this->_tagData._experience2011_low, this->_tagData._experience2011_high) + (uint32_t)this->_tagData._experience2012 + this->_tagData._experience2013;
	this->_coins = this->_tagData._coinCount;
	this->_cumulativeTime = this->_tagData._cumulativeTime;
	this->_platformUse = (this->_tagData._platformUse2013 << 8) | this->_tagData._platformUse2011;

	     if(this->_tagData._hat2011 > 0) this->_hatType = (kTfbSpyroTag_HatType)this->_tagData._hat2011;
	else if(this->_tagData._hat2012 > 0) this->_hatType = (kTfbSpyroTag_HatType)this->_tagData._hat2012;
	else if(this->_tagData._hat2013 > 0) this->_hatType = (kTfbSpyroTag_HatType)this->_tagData._hat2013;
	else if(this->_tagData._hat2015 > 0) this->_hatType = (kTfbSpyroTag_HatType)(this->_tagData._hat2015 + kTfbSpyroTag_Hat_OFFSET_2015);
	else                                 this->_hatType = kTfbSpyroTag_Hat_NONE;

	this->_trinketType = static_cast<kTfbSpyroTag_TrinketType>(this->_tagData._trinketType);

	uint32_t flags1 = to24(this->_tagData._flags1_low, this->_tagData._flags1_high);
	this->_upgrades = ((this->_tagData._flags2 & 0xF) << 10) | (flags1 & 0x3FF);
	this->_elementCollectionCounts[0] = (flags1 >> 10) & 3;
	this->_elementCollectionCounts[1] = (flags1 >> 14) & 7;
	this->_elementCollection = this->_elementCollectionCounts[0] + this->_elementCollectionCounts[1] + ((this->_tagData._flags2 >> 11) & 7);
	this->_accoladeRanks[0] = (this->_tagData._flags2 >> 9) & 3;
	this->_accoladeRanks[1] = (this->_tagData._flags2 >> 4) & 3;

	memcpy(&this->_nickname, &this->_tagData._nickname, 0x20);
}



//=============================================================================
// StoreRemainingData: Reads the remaining data from the tag, i.e. stuff that
// doesn't have a visual effect on the character, into this instance
//=============================================================================
void Runes::PortalTag::StoreRemainingData()
{
	this->_firstUsed = this->_tagData._firstUsed;
	this->_recentlyUsed = this->_tagData._recentlyUsed;
	this->_heroics = (static_cast<uint64_t>(to24(this->_tagData._heroics2012_low, this->_tagData._heroics2012_high)) << 32) | this->_tagData._heroics2011;
	this->_ownerCount = this->_tagData._ownerCount;
	this->_heroPoints = this->_tagData._heroPoints;
	StoreQuestsGiants();
	StoreQuestsSwapForce();
}



//=============================================================================
// StoreQuestsGiants: Store quest data from Giants into this instance
//=============================================================================
void Runes::PortalTag::StoreQuestsGiants()
{
	uint64_t questsLow = this->_tagData._sgQuestsLow;
	uint8_t questsHigh = this->_tagData._sgQuestsHigh;
	this->_giantsQuests[0] = questsLow & bitsToMask(kQuestGiantsMonsterMasherBits); 	questsLow >>= kQuestGiantsMonsterMasherBits;
	questsLow |= (uint64_t)questsHigh << 54;
	this->_giantsQuests[1] = questsLow & bitsToMask(kQuestGiantsBattleChampBits); 		questsLow >>= kQuestGiantsBattleChampBits;
	this->_giantsQuests[2] = questsLow & bitsToMask(kQuestGiantsChowHoundBits); 		questsLow >>= kQuestGiantsChowHoundBits;
	this->_giantsQuests[3] = questsLow & bitsToMask(kQuestGiantsHeroicChallengerBits); 	questsLow >>= kQuestGiantsHeroicChallengerBits;
	this->_giantsQuests[4] = questsLow & bitsToMask(kQuestGiantsArenaArtistBits); 		questsLow >>= kQuestGiantsArenaArtistBits;
	this->_giantsQuests[5] = questsLow & bitsToMask(kQuestGiantsElementalistBits); 		questsLow >>= kQuestGiantsElementalistBits;

	uint8_t elementQuests[2];
	getQuestsGiantsElementalBits(elementQuests);

	this->_giantsQuests[6] = questsLow & bitsToMask(elementQuests[0]); 	questsLow >>= elementQuests[0];
	this->_giantsQuests[7] = questsLow & bitsToMask(elementQuests[1]); 	questsLow >>= elementQuests[1];
	this->_giantsQuests[8] = (questsLow & bitsToMask(kQuestSwapForceIndividualBits)) | ((uint16_t)(questsHigh & 2) << 14);
}



//=============================================================================
// FillQuestsGiants: Output quest data from Giants into the original data structure
//=============================================================================
void Runes::PortalTag::FillQuestsGiants()
{
	uint8_t accum = 0;
	this->_tagData._sgQuestsLow = 0;
	this->_tagData._sgQuestsHigh = 0;
	this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[0] & bitsToMask(kQuestGiantsMonsterMasherBits)) << accum;    accum += kQuestGiantsMonsterMasherBits;
	this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[1] & bitsToMask(kQuestGiantsBattleChampBits)) << accum;      accum += kQuestGiantsBattleChampBits;
	this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[2] & bitsToMask(kQuestGiantsChowHoundBits)) << accum;        accum += kQuestGiantsChowHoundBits;
	this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[3] & bitsToMask(kQuestGiantsHeroicChallengerBits)) << accum; accum += kQuestGiantsHeroicChallengerBits;
	this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[4] & bitsToMask(kQuestGiantsArenaArtistBits)) << accum;      accum += kQuestGiantsArenaArtistBits;
	this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[5] & bitsToMask(kQuestGiantsElementalistBits)) << accum;     accum += kQuestGiantsElementalistBits;

	uint8_t elementQuests[2];
	getQuestsGiantsElementalBits(elementQuests);

	this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[6] & bitsToMask(elementQuests[0])) << accum; accum += elementQuests[0];
	this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[7] & bitsToMask(elementQuests[1])) << accum; accum += elementQuests[1];

	if(accum > 48)	//if the individual quests will overflow into _sgQuestsHigh
	{
		this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[8] & bitsToMask(64 - accum)) << accum;
		this->_tagData._sgQuestsHigh |= this->_giantsQuests[8] >> (64 - accum);
	}
	else
	{
		this->_tagData._sgQuestsLow |= ((uint64_t)this->_giantsQuests[8] & bitsToMask(16)) << accum;
	}
}



//=============================================================================
// getQuestsGiantsElementalBits: Gets the bit length of the quests based on the
// character's element.
//=============================================================================
void Runes::PortalTag::getQuestsGiantsElementalBits(uint8_t* bits)
{
	FigureToyData* figure = ToyDataManager::getInstance()->LookupCharacter(this->_toyType);
	if (!figure)
	{
		return;
	}

	switch (figure->_element)
	{
		case eET_Earth:
			bits[0] = kQuestGiantsEarthWreckerBits;
			bits[1] = kQuestGiantsEarthStonesmithBits;
			break;
		case eET_Water:
			bits[0] = kQuestGiantsWaterExtinguisherBits;
			bits[1] = kQuestGiantsWaterWaterfallBits;
			break;
		case eET_Air:
			bits[0] = kQuestGiantsAirFromAboveBits;
			bits[1] = kQuestGiantsAirSkyLooterBits;
			break;
		case eET_Fire:
			bits[0] = kQuestGiantsFireBombardierBits;
			bits[1] = kQuestGiantsFireSteamerBits;
			break;
		case eET_Life:
			bits[0] = kQuestGiantsLifeFullyStockedBits;
			bits[1] = kQuestGiantsLifeMelonMaestroBits;
			break;
		case eET_Death:
			bits[0] = kQuestGiantsUndeadBossedAroundBits;
			bits[1] = kQuestGiantsUndeadByAThreadBits;
			break;
		case eET_Magic:
			bits[0] = kQuestGiantsMagicPuzzlePowerBits;
			bits[1] = kQuestGiantsMagicWarpWomperBits;
			break;
		case eET_Tech:
			bits[0] = kQuestGiantsTechMagicIsntMightBits;
			bits[1] = kQuestGiantsTechCrackerBits;
			break;
		default:
			return;
	}
}



//=============================================================================
// StoreQuestsSwapForce: Store quest data from Swap Force into this instance
//=============================================================================
void Runes::PortalTag::StoreQuestsSwapForce()
{
	uint64_t questsLow = this->_tagData._ssfQuestsLow;
	uint8_t questsHigh = this->_tagData._ssfQuestsHigh;
	this->_swapforceQuests[0] = questsLow & bitsToMask(kQuestSwapForceBadguyBasherBits); 		questsLow >>= kQuestSwapForceBadguyBasherBits;
	this->_swapforceQuests[1] = questsLow & bitsToMask(kQuestSwapForceFruitFrontiersmanBits); 	questsLow >>= kQuestSwapForceFruitFrontiersmanBits;
	this->_swapforceQuests[2] = questsLow & bitsToMask(kQuestSwapForceFlawlessChallengerBits); 	questsLow >>= kQuestSwapForceFlawlessChallengerBits;
	this->_swapforceQuests[3] = questsLow & bitsToMask(kQuestSwapForceTrueGladiatorBits); 		questsLow >>= kQuestSwapForceTrueGladiatorBits;
	this->_swapforceQuests[4] = questsLow & bitsToMask(kQuestSwapForceTotallyMaxedOutBits); 	questsLow >>= kQuestSwapForceTotallyMaxedOutBits;
	this->_swapforceQuests[5] = questsLow & bitsToMask(kQuestSwapForceElementalistBits); 		questsLow >>= kQuestSwapForceElementalistBits;
	this->_swapforceQuests[6] = questsLow & bitsToMask(kQuestSwapForceElemental1Bits); 			questsLow >>= kQuestSwapForceElemental1Bits;
	this->_swapforceQuests[7] = questsLow & bitsToMask(kQuestSwapForceElemental2Bits); 			questsLow >>= kQuestSwapForceElemental2Bits;
	this->_swapforceQuests[8] = (questsLow & bitsToMask(kQuestSwapForceIndividualBits)) | ((uint16_t)(questsHigh & 3) << 14);
}



//=============================================================================
// StoreQuestsSwapForce: Outut quest data from Swap Force into the original
// data structure
//=============================================================================
void Runes::PortalTag::FillQuestsSwapForce()
{
	this->_tagData._ssfQuestsHigh = (this->_swapforceQuests[8] >> 14) & bitsToMask(2);
	this->_tagData._ssfQuestsLow = this->_swapforceQuests[8] & bitsToMask(14);
	this->_tagData._ssfQuestsLow <<= kQuestSwapForceElemental2Bits;         this->_tagData._ssfQuestsLow |= this->_swapforceQuests[7] & bitsToMask(kQuestSwapForceElemental2Bits);
	this->_tagData._ssfQuestsLow <<= kQuestSwapForceElemental1Bits;         this->_tagData._ssfQuestsLow |= this->_swapforceQuests[6] & bitsToMask(kQuestSwapForceElemental1Bits);
	this->_tagData._ssfQuestsLow <<= kQuestSwapForceElementalistBits;       this->_tagData._ssfQuestsLow |= this->_swapforceQuests[5] & bitsToMask(kQuestSwapForceElementalistBits);
	this->_tagData._ssfQuestsLow <<= kQuestSwapForceTotallyMaxedOutBits;    this->_tagData._ssfQuestsLow |= this->_swapforceQuests[4] & bitsToMask(kQuestSwapForceTotallyMaxedOutBits);
	this->_tagData._ssfQuestsLow <<= kQuestSwapForceTrueGladiatorBits;      this->_tagData._ssfQuestsLow |= this->_swapforceQuests[3] & bitsToMask(kQuestSwapForceTrueGladiatorBits);
	this->_tagData._ssfQuestsLow <<= kQuestSwapForceFlawlessChallengerBits; this->_tagData._ssfQuestsLow |= this->_swapforceQuests[2] & bitsToMask(kQuestSwapForceFlawlessChallengerBits);
	this->_tagData._ssfQuestsLow <<= kQuestSwapForceFruitFrontiersmanBits;  this->_tagData._ssfQuestsLow |= this->_swapforceQuests[1] & bitsToMask(kQuestSwapForceFruitFrontiersmanBits);
	this->_tagData._ssfQuestsLow <<= kQuestSwapForceBadguyBasherBits;       this->_tagData._ssfQuestsLow |= this->_swapforceQuests[0] & bitsToMask(kQuestSwapForceBadguyBasherBits);
}



//=============================================================================
// StoreQuestsSwapForce: Outut Magic moment and remaining data into the
// original data structure
//=============================================================================
void Runes::PortalTag::FillOutputFromStoredData()
{
	Runes::PortalTagData* tagData = &this->_tagData;

	//Set exp
	uint32_t currentExp = this->_exp;
	tagData->_experience2011_low = static_cast<uint16_t>(currentExp > 33000 ? 33000 : currentExp);
	tagData->_experience2011_high = 0;
	if(currentExp > 33000) currentExp -= 33000;
	else currentExp = 0;

	if((this->_subType >> 0xC) > 1)
	{
		tagData->_experience2012 = static_cast<uint16_t>(currentExp > 63500 ? 63500 : currentExp);
		if(currentExp > 63500) currentExp -= 63500;
		else currentExp = 0;
	}
	else
	{
		tagData->_experience2012 = static_cast<uint16_t>(currentExp > 0xFFFF ? 0xFFFF : currentExp);
		if(currentExp > 0xFFFF) currentExp -= 0xFFFF;
		else currentExp = 0;
	}

	tagData->_experience2013 = (currentExp > 101000 ? 101000 : currentExp);
	if(currentExp > 101000) currentExp -= 101000;
	else currentExp = 0;

	//Set money
	tagData->_coinCount = this->_coins;

	memcpy(tagData->_nickname, &this->_nickname, 0x20);

	//Set cumulative time
	tagData->_cumulativeTime = this->_cumulativeTime;
	//Set hero points
	tagData->_heroPoints = this->_heroPoints;
	//Set owner count
	tagData->_ownerCount       = this->_ownerCount;
	//Set heroics
	tagData->_heroics2011      =  this->_heroics & 0xFFFFFFFF;
	tagData->_heroics2012_low  = (this->_heroics >> 32) & 0xFFFF;
	tagData->_heroics2012_high = (this->_heroics >> 48) & 0xFF;
	//Set portal placed times
	tagData->_recentlyUsed     = this->_recentlyUsed;
	tagData->_firstUsed        = this->_firstUsed;

	// set region count
	tagData->_regionCountCoded = 1;

	//Set hat type
	this->_tagData._hat2011 = kTfbSpyroTag_Hat_NONE;
	this->_tagData._hat2012 = kTfbSpyroTag_Hat_NONE;
	this->_tagData._hat2013 = kTfbSpyroTag_Hat_NONE;
	this->_tagData._hat2015 = kTfbSpyroTag_Hat_NONE;
	     if(this->_hatType >= kTfbSpyroTag_Hat_OFFSET_2015) this->_tagData._hat2015 = static_cast<uint8_t>(this->_hatType - kTfbSpyroTag_Hat_OFFSET_2015);
	else if(this->_hatType >= kTfbSpyroTag_Hat_MIN_2013)    this->_tagData._hat2013 = static_cast<uint8_t>(this->_hatType);
	else if(this->_hatType >= kTfbSpyroTag_Hat_MIN_2012)    this->_tagData._hat2012 = static_cast<uint8_t>(this->_hatType);
	else                                                    this->_tagData._hat2011 = static_cast<uint8_t>(this->_hatType);

	// Set trinket type
	this->_tagData._trinketType = this->_trinketType;

	// Upgrades
	this->_tagData._flags1_low = (this->_tagData._flags1_low & ~0x3FF) | (this->_upgrades & 0x3FF);
	this->_tagData._flags2 = (this->_tagData._flags2 & ~0x063F)
	                       | (std::max<uint16_t>(this->_accoladeRanks[0], 0x3u) << 4)
	                       | (std::max<uint16_t>(this->_accoladeRanks[1], 0x3u) << 9)
	                       | ((this->_upgrades >> 10) & 0xF);

	this->FillQuestsGiants();
	this->FillQuestsSwapForce();
}



//=============================================================================
// FillRfidTagWithStoredData: Fill memory with the stored data
//=============================================================================
void Runes::PortalTag::FillRfidTagWithStoredData()
{
	this->_tagData._areaSequence0++;
	this->_tagData._areaSequence1++;
	this->_area0regionIndex = 1 - this->_area0regionIndex;
	this->_area1regionIndex = 1 - this->_area1regionIndex;

	this->FillOutputFromStoredData();

	// Rewrite checksums
	this->ComputeTagDataChecksums(
		this->_tagData._crcType6,
		this->_tagData._crcType3,
		this->_tagData._crcType2,
		this->_tagData._crcType1
	);

	_rfidTag->SaveBlocks(((uint8_t*)&this->_tagData) + 0x00, this->_area0regionIndex ? 0x24 : 0x08, 0x7);
	_rfidTag->SaveBlocks(((uint8_t*)&this->_tagData) + 0x70, this->_area1regionIndex ? 0x2D : 0x11, 0x4);
}



//=============================================================================
// ComputeLevel: Determine which level this skylander is
//=============================================================================
uint8_t Runes::PortalTag::ComputeLevel()
{
	for(int8_t l = kExperienceLevelCount - 1; l >= 0; l--)
	{
		if(_exp >= experienceForLevelMap[l]) return (uint8_t)(l+1);
	}
	return 1;
}



//=============================================================================
// ReadFromFile: Read tag data from a figure dump file
//=============================================================================
void Runes::PortalTag::ReadFromFile(const char* fileName)
{
	this->_tagHeaderStored = false;
	this->_tagMagicMomentStored = false;
	this->_tagRemainingDataStored = false;
	this->_tagDataStored = false;

	if (!this->_rfidTag)
	{
		this->_rfidTag = new RfidTag(false);
	}

	this->_rfidTag->ReadFromFile(fileName);

	this->StoreHeader();
	this->StoreMagicMoment();
	this->StoreRemainingData();
}



//=============================================================================
// SaveToFile: Save tag data to a figure dump file
//=============================================================================
void Runes::PortalTag::SaveToFile(const char* fileName)
{
	FillRfidTagWithStoredData();

	//this->DebugSaveTagData();
	_rfidTag->SaveToFile(fileName);
}



//=============================================================================
// ComputeTagDataChecksums: Compute the checksums for the data
//=============================================================================
void Runes::PortalTag::ComputeTagDataChecksums(uint16_t& crc6, uint16_t& crc3, uint16_t& crc2, uint16_t& crc1) const
{
	// In case someone tries storing checksums directly into the tagdata
	uint8_t tagDataCopy[sizeof(this->_tagData)];
	memcpy(tagDataCopy, &this->_tagData, sizeof(this->_tagData));

	char checksumBuffer[0x110] = {};

	//Type 6
	memcpy(checksumBuffer, &tagDataCopy[7 * BLOCK_SIZE], 4 * BLOCK_SIZE);
	checksumBuffer[0] = 6;
	checksumBuffer[1] = 1;
	crc6 = crc16(checksumBuffer, 0x04 * BLOCK_SIZE);
	// Clear it since later checksums may use that space
	memset(checksumBuffer, 0x00, 0x04 * BLOCK_SIZE);

	//Type 3
	memcpy(checksumBuffer, &tagDataCopy[4 * BLOCK_SIZE], 3 * BLOCK_SIZE);
	crc3 = crc16(checksumBuffer, 0x11 * BLOCK_SIZE);

	//Type 2
	memcpy(checksumBuffer, &tagDataCopy[1 * BLOCK_SIZE], 3 * BLOCK_SIZE);
	crc2 = crc16(checksumBuffer, 0x03 * BLOCK_SIZE);

	//Type 1
	memcpy(checksumBuffer, &tagDataCopy[0], BLOCK_SIZE);
	checksumBuffer[offsetof(Runes::PortalTagData, _crcType1) + 0] = 0x05;
	checksumBuffer[offsetof(Runes::PortalTagData, _crcType1) + 1] = 0x00;
	checksumBuffer[offsetof(Runes::PortalTagData, _crcType2) + 0] = (crc2 >> 0) & 0xFF;
	checksumBuffer[offsetof(Runes::PortalTagData, _crcType2) + 1] = (crc2 >> 8) & 0xFF;
	checksumBuffer[offsetof(Runes::PortalTagData, _crcType3) + 0] = (crc3 >> 0) & 0xFF;
	checksumBuffer[offsetof(Runes::PortalTagData, _crcType3) + 1] = (crc3 >> 8) & 0xFF;
	crc1 = crc16(checksumBuffer, 0x01 * BLOCK_SIZE);
}



//=============================================================================
// getExperience: Gets the total experience this skylander has
//=============================================================================
uint32_t Runes::PortalTagData::getExperience()
{
	return to24(this->_experience2011_low, this->_experience2011_high) + (uint32_t)this->_experience2012 + this->_experience2013;
}



//=============================================================================
// setExperience: Sets the experience of this skylander
//=============================================================================
void Runes::PortalTagData::setExperience(uint32_t experience)
{
	uint32_t currentExp = experience;
	this->_experience2011_low = 0;
	this->_experience2011_high = 0;
	this->_experience2012 = 0;
	this->_experience2013 = 0;

	//2011 (level 1->10)
	if(currentExp >= 33000)
	{
		this->_experience2011_low = 33000;
		currentExp -= 33000;
	}
	else
	{
		this->_experience2011_low = (uint16_t)currentExp;
		return;
	}
	//2012 (level 10->15)
	if(currentExp >= 63500)
	{
		this->_experience2012 = 63500;
		currentExp -= 63500;
	}
	else
	{
		this->_experience2012 = static_cast<uint16_t>(currentExp);
		return;
	}
	//2013 (level 15->20)
	if(currentExp >= 101000)
	{
		this->_experience2013 = 101000;
	}
	else
	{
		this->_experience2013 = currentExp;
		return;
	}
}



//=============================================================================
// getMoney: Get the money this skylander has
//=============================================================================
uint16_t Runes::PortalTagData::getMoney()
{
	return this->_coinCount;
}



//=============================================================================
// setMoney: Set the money this skylander has
//=============================================================================
void Runes::PortalTagData::setMoney(uint16_t money)
{
	this->_coinCount = money;
}



//=============================================================================
// getHat: Get the hat this skylander has
//=============================================================================
kTfbSpyroTag_HatType Runes::PortalTagData::getHat()
{
	if(this->_hat2011 > 0) return (kTfbSpyroTag_HatType)this->_hat2011;
	if(this->_hat2012 > 0) return (kTfbSpyroTag_HatType)this->_hat2012;
	if(this->_hat2013 > 0) return (kTfbSpyroTag_HatType)this->_hat2013;
	if(this->_hat2015 > 0) return (kTfbSpyroTag_HatType)(this->_hat2015 + kTfbSpyroTag_Hat_OFFSET_2015);
	return kTfbSpyroTag_Hat_NONE;
}



//=============================================================================
// setHat: Set the hat this skylander has
//=============================================================================
void Runes::PortalTagData::setHat(kTfbSpyroTag_HatType hat)
{
	this->_hat2011 = 0;
	this->_hat2012 = 0;
	this->_hat2013 = 0;
	this->_hat2015 = 0;
	if(hat <= kTfbSpyroTag_Hat_MAX_2011)
	{
		this->_hat2011 = static_cast<uint8_t>(hat);
		return;
	}
	else if(hat <= kTfbSpyroTag_Hat_MAX_2012)
	{
		this->_hat2012 = static_cast<uint8_t>(hat);
		return;
	}
	else if(hat <= kTfbSpyroTag_Hat_MAX_2014)
	{
		this->_hat2013 = static_cast<uint8_t>(hat);
		return;
	}
	else if(hat >= kTfbSpyroTag_Hat_MIN_2015 && hat <= kTfbSpyroTag_Hat_MAX_2015)
	{
		this->_hat2015 = static_cast<uint8_t>(hat - kTfbSpyroTag_Hat_OFFSET_2015);
		return;
	}
	printf("Invalid Hat ID");
}



//=============================================================================
// isCore: Determines whether this skylander is a core or not
//=============================================================================
bool Runes::PortalTag::isCore() const
{
	return (this->_toyType >= kTfbSpyroTag_ToyType_CHARACTER_2011 && this->_toyType <= kTfbSpyroTag_ToyType_CHARACTER_2011_MAX)
	    || (this->_toyType >= kTfbSpyroTag_ToyType_Character_2012 && this->_toyType <= kTfbSpyroTag_ToyType_Character_2012_MAX)
	    || (this->_toyType >= kTfbSpyroTag_ToyType_Character_2013 && this->_toyType <= kTfbSpyroTag_ToyType_Character_2013_MAX)
	    || (this->_toyType >= kTfbSpyroTag_ToyType_Character_2014 && this->_toyType <= kTfbSpyroTag_ToyType_Character_2014_MAX)
	    || (this->_toyType >= kTfbSpyroTag_ToyType_CHARACTER_2015 && this->_toyType <= kTfbSpyroTag_ToyType_CHARACTER_2015_MAX)
	    || (this->_toyType >= kTfbSpyroTag_ToyType_CHARACTER_2016 && this->_toyType <= kTfbSpyroTag_ToyType_CHARACTER_2016_MAX)
	    || (this->_toyType >= kTfbSpyroTag_ToyType_LEGENDARY      && this->_toyType <= kTfbSpyroTag_ToyType_LEGENDARY_MAX)
	    || (this->_toyType >= kTfbSpyroTag_ToyType_PET            && this->_toyType <= kTfbSpyroTag_ToyType_PET_MAX)
	    || (this->_toyType == kTfbSpyroTag_ToyType_Character_DebugTitan)  // Test Titan
	    || (this->_toyType == kTfbSpyroTag_ToyType_Character_DebugMinion) // Debug Minion
	    || (this->_toyType == kTfbSpyroTag_ToyType_Character_Template)    // Template Legacy
	    || (this->_toyType == kTfbSpyroTag_ToyType_Character_DEBUGCore)   // Debug CORE
	    || (this->_toyType == kTfbSpyroTag_ToyType_Character_DEBUGGiant)  // Debug GIANT
	    || (this->_toyType == kTfbSpyroTag_ToyType_Character_DEBUGRanger) // Debug RANGER
	;
}



//=============================================================================
// getToyYear: Gets the toy year for this toy
//=============================================================================
ESkylandersGame Runes::PortalTag::getToyYear() const
{
	if ((this->_toyType >= kTfbSpyroTag_ToyType_CHARACTER_2011 && this->_toyType <= kTfbSpyroTag_ToyType_CHARACTER_2011_MAX)
	 || (this->_toyType >= kTfbSpyroTag_ToyType_ITEM_2011 && this->_toyType <= kTfbSpyroTag_ToyType_ITEM_2011_MAX)
	 || (this->_toyType >= kTfbSpyroTag_ToyType_LEGENDARY && this->_toyType <= kTfbSpyroTag_ToyType_LEGENDARY_MAX)
	 || (this->_toyType >= kTfbSpyroTag_ToyType_EXPANSION && this->_toyType <= kTfbSpyroTag_ToyType_EXPANSION_MAX)
	 || this->_toyType == kTfbSpyroTag_ToyType_Pet_Terrafin
	 || this->_toyType == kTfbSpyroTag_ToyType_Pet_GillGrunt
	 || this->_toyType == kTfbSpyroTag_ToyType_Pet_TriggerHappy
	 || this->_toyType == kTfbSpyroTag_ToyType_Pet_StealthElf
	 || this->_toyType == kTfbSpyroTag_ToyType_Character_DebugMinion
	 )
	{
		return eSG_Spyro2011;
	}
	else if ((this->_toyType >= kTfbSpyroTag_ToyType_Character_2012 && this->_toyType <= kTfbSpyroTag_ToyType_Character_2012_MAX)
	      || this->_toyType == 98) // TestTitan
	{
		return eSG_Giants2012;
	}
	else if ((this->_toyType >= kTfbSpyroTag_ToyType_Character_2013    && this->_toyType <= kTfbSpyroTag_ToyType_Character_2013_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_Shapeshifter_BODY && this->_toyType <= kTfbSpyroTag_ToyType_Shapeshifter_BODY_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_Shapeshifter_LEGS && this->_toyType <= kTfbSpyroTag_ToyType_Shapeshifter_LEGS_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_EXPANSION_2013    && this->_toyType <= kTfbSpyroTag_ToyType_EXPANSION_2013_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_ITEM_2013         && this->_toyType <= kTfbSpyroTag_ToyType_ITEM_2013_MAX)
	      || this->_toyType == kTfbSpyroTag_ToyType_Shapeshifter_Body_Template
	      || this->_toyType == kTfbSpyroTag_ToyType_Shapeshifter_Legs_Template
		  || this->_toyType == kTfbSpyroTag_ToyType_Character_Template
	)
	{
		return eSG_Shapeshifters2013;
	}
	else if ((this->_toyType >= kTfbSpyroTag_ToyType_Character_2014    && this->_toyType <= kTfbSpyroTag_ToyType_Character_2014_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_EXPANSION_2014    && this->_toyType <= kTfbSpyroTag_ToyType_EXPANSION_2014_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_ITEM_2014         && this->_toyType <= kTfbSpyroTag_ToyType_ITEM_2014_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_PET               && this->_toyType <= kTfbSpyroTag_ToyType_PET_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_TRAP_2014         && this->_toyType <= kTfbSpyroTag_ToyType_TRAP_2014_MAX)
	      || this->_toyType == kTfbSpyroTag_ToyType_Character_DEBUGCore   // DEBUG Core
	      || this->_toyType == kTfbSpyroTag_ToyType_Character_DEBUGGiant  // DEBUG Giant
	      || this->_toyType == kTfbSpyroTag_ToyType_Character_DEBUGRanger // Debug Ranger
	)
	{
		return eSG_TrapTeam2014;
	}
	else if ((this->_toyType >= kTfbSpyroTag_ToyType_CHARACTER_2015    && this->_toyType <= kTfbSpyroTag_ToyType_CHARACTER_2015_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_VEHICLE_2015      && this->_toyType <= kTfbSpyroTag_ToyType_VEHICLE_2015_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_RACING_PACK_2015  && this->_toyType <= kTfbSpyroTag_ToyType_RACING_PACK_2015_MAX)
		  || this->_toyType == kTfbSpyroTag_ToyType_Character_NightFall_Error
		  || this->_toyType == kTfbSpyroTag_ToyType_Vehicle_Template
		  || this->_toyType == kTfbSpyroTag_ToyType_Vehicle_TemplateLand
		  || this->_toyType == kTfbSpyroTag_ToyType_Vehicle_TemplateAir
		  || this->_toyType == kTfbSpyroTag_ToyType_Vehicle_TemplateSea
	)
	{
		return eSG_Superchargers2015;
	}
	else if ((this->_toyType >= kTfbSpyroTag_ToyType_CHARACTER_2016 && this->_toyType <= kTfbSpyroTag_ToyType_CHARACTER_2016_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_EXPANSION_2016 && this->_toyType <= kTfbSpyroTag_ToyType_EXPANSION_2016_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_2016           && this->_toyType <= kTfbSpyroTag_ToyType_2016_MAX)
	      || (this->_toyType >= kTfbSpyroTag_ToyType_CYOS           && this->_toyType <= kTfbSpyroTag_ToyType_CYOS_MAX)
	      || this->_toyType == kTfbSpyroTag_ToyType_Imaginite_Chest
	      || this->_toyType == kTfbSpyroTag_ToyType_Imaginite_Chest_In_Game
	      || this->_toyType == kTfbSpyroTag_ToyType_Imaginite_Chest_From_MTX
	)
	{
		// Incomplete
		return eSG_Skylanders2016;
	}

	return eSG_Invalid;
}



//=============================================================================
// isSwapForceTop: Determines whether this skylander is a top swapper half
//=============================================================================
bool Runes::PortalTag::isSwapForceTop() const
{
	return (this->_toyType >= kTfbSpyroTag_ToyType_Shapeshifter_BODY && this->_toyType <= kTfbSpyroTag_ToyType_Shapeshifter_BODY_MAX)
	    || (this->_toyType == kTfbSpyroTag_ToyType_Shapeshifter_Body_Template) // Template Top
	;
}



//=============================================================================
// isSwapForceBottom: Determines whether this skylander is a bottom swapper half
//=============================================================================
bool Runes::PortalTag::isSwapForceBottom() const
{
	return (this->_toyType >= kTfbSpyroTag_ToyType_Shapeshifter_LEGS && this->_toyType <= kTfbSpyroTag_ToyType_Shapeshifter_LEGS_MAX)
	    || (this->_toyType == kTfbSpyroTag_ToyType_Shapeshifter_Legs_Template) // Template Bottom
	;
}



//=============================================================================
// isSwapForcePart: Determines whether this skylander is a swapper half
//=============================================================================
bool Runes::PortalTag::isSwapForcePart() const
{
	return isSwapForceTop() || isSwapForceBottom();
}



//=============================================================================
// isTrap: Determines whether this skylander is a trap or not
//=============================================================================
bool Runes::PortalTag::isTrap() const
{
	return this->_toyType >= kTfbSpyroTag_ToyType_TRAP_2014 && this->_toyType <= kTfbSpyroTag_ToyType_TRAP_2014_MAX;
}



//=============================================================================
// isVehicle: Determines whether this skylander is a vehicle or not
//=============================================================================
bool Runes::PortalTag::isVehicle() const
{
	return (this->_toyType >= kTfbSpyroTag_ToyType_VEHICLE_2015 && this->_toyType <= kTfbSpyroTag_ToyType_VEHICLE_2015_MAX)
		|| this->_toyType == kTfbSpyroTag_ToyType_Vehicle_Template || this->_toyType == kTfbSpyroTag_ToyType_Vehicle_TemplateLand
		|| this->_toyType == kTfbSpyroTag_ToyType_Vehicle_TemplateAir || this->_toyType == kTfbSpyroTag_ToyType_Vehicle_TemplateSea;
}



//=============================================================================
// GetUpgrade: Gets a property of the upgrades, either 0 or 1
//=============================================================================
uint8_t Runes::PortalTag::GetUpgrade(Upgrade upgrade) const
{
	int8_t bitIndex = DecodeUpgradeEnum(upgrade);
	if (bitIndex < 0)
	{
		return 0;
	}
	return (_upgrades >> bitIndex) & 1;
}



//=============================================================================
// SetUpgrade: Sets a property of the upgrades, value must be 0 or 1
//=============================================================================
void Runes::PortalTag::SetUpgrade(Upgrade upgrade, uint8_t value)
{
	// Don't pass something other than 0 or 1 :P
	value = value & 1;

	uint8_t bitIndex = DecodeUpgradeEnum(upgrade);
	if (bitIndex >= 0)
	{
		_upgrades = (_upgrades & ~(1 << bitIndex)) | (value << bitIndex);
	}
}



//=============================================================================
// DecodeUpgradeEnum: Decodes the upgrade enum and gets the exact bit index for it
//=============================================================================
int8_t Runes::PortalTag::DecodeUpgradeEnum(Upgrade upgrade) const
{
	int8_t bitIndex = static_cast<int8_t>(upgrade) & 0xF;

	if (upgrade & kUpgradeSpecificPath)
	{
		// Yes it recurses, cry about it
		UpgradePath selected  = static_cast<UpgradePath>(GetUpgrade(kUpgradeSelectedPath));
		UpgradePath requested = static_cast<UpgradePath>((upgrade >> kUpgradeSpecificPathShift) & 1);

		if (selected == requested)
		{
			bitIndex += kUpgradeActivePathStart;
		}
		else
		{
			bitIndex += kUpgradeAltPathStart;
		}
	}

	// Remap bit indices for swappers
	if (isSwapForcePart())
	{
		static constexpr std::array<int8_t, 14> kSwapperIndices = {
			0,  // kUpgradePathChoiceMade
			1,  // kUpgradeSelectedPath
			2,  // kUpgradeBase1
			3,  // kUpgradeBase2
			4,  // kUpgradeBase3
			-1, // kUpgradeBase4
			5,  // kUpgradeActivePathUpgrade1
			6,  // kUpgradeActivePathUpgrade2
			-1, // kUpgradeActivePathUpgrade3
			7,  // kUpgradeSoulgem
			-1, // kUpgradeWowpow
			8,  // kUpgradeAltPathUpgrade1
			9,  // kUpgradeAltPathUpgrade2
			-1, // kUpgradeAltPathUpgrade3
		};

		if (bitIndex <= kSwapperIndices.size())
		{
			bitIndex = kSwapperIndices[bitIndex];
		}
		else
		{
			bitIndex = -1;
		}
	}

	return bitIndex;
}



//=============================================================================
// GetHeroic: Gets the heroic with the specified index
//=============================================================================
bool Runes::PortalTag::GetHeroic(uint8_t heroic) const
{
	return (_heroics >> heroic) & 1;
}



//=============================================================================
// SetHeroic: Sets the heroic with the specified index
//=============================================================================
void Runes::PortalTag::SetHeroic(uint8_t heroic, bool value)
{
	_heroics = static_cast<uint64_t>(static_cast<uint64_t>(_heroics & ~static_cast<uint64_t>(1ull << heroic)) | (static_cast<uint64_t>(static_cast<uint64_t>(value ? 1ull : 0ull) << heroic)));
}



//=============================================================================
// Verify: Ensures the figure isn't corrupt
//=============================================================================
Runes::VerifyStatus Runes::PortalTag::Verify() const
{
	uint16_t crc6 = 0;
	uint16_t crc3 = 0;
	uint16_t crc2 = 0;
	uint16_t crc1 = 0;

	ComputeTagDataChecksums(crc6, crc3, crc2, crc1);

	VerifyStatus status = VerifyStatus::kSuccess;

	if (crc6 != this->_tagData._crcType6
	 && this->_tagData._regionCountCoded >= 1)
	{
		status |= VerifyStatus::kRegion0Area1;
	}

	if (crc3 != this->_tagData._crcType3)
	{
		status |= VerifyStatus::kRegion0RemainingData1;
	}

	if (crc2 != this->_tagData._crcType2)
	{
		status |= VerifyStatus::kRegion0MagicMoment1;
	}

	if (crc1 != this->_tagData._crcType1)
	{
		status |= VerifyStatus::kRegion0Header;
	}

	return status;
}
