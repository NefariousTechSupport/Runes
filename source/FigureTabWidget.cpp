/*
	File:
		FigureTabWidget.cpp

	Description:
		UI Widget for a figure.
*/


#include "FigureTabWidget.hpp"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTextEdit>

#include "kTfbSpyroTag_HatType.hpp"
#include "kTfbSpyroTag_TrinketType.hpp"
#include "Constants.hpp"
#include "RunesDebug.hpp"
#include "HeroicsNames.hpp"
#include "RunesMainWidget.hpp"
#include "toydata.hpp"

#define intToChecked(value) ((value) != 0 ? Qt::Checked : Qt::Unchecked)



//=============================================================================
// FigureTabWidget: Constructor for the FigureTabWidget.
//=============================================================================
FigureTabWidget::FigureTabWidget(QWidget* parent)
: QWidget(parent)
, _tag(nullptr)
, _spinExp(nullptr)
, _spinMoney(nullptr)
, _spinHeroPoints(nullptr)
, _cmbLevelNumber(nullptr)
, _cmbHat(nullptr)
, _cmbTrinket(nullptr)
, _txtNickname(nullptr)
, _lblToyName(nullptr)
, _lblTimePlayed(nullptr)
, _lblFirstTouched(nullptr)
, _lblRecentlyTouched(nullptr)
, _lblWebcode(nullptr)
, _sgInvalidElement1(nullptr)
, _sgInvalidElement2(nullptr)
, _ssfInvalidElement1(nullptr)
, _ssfInvalidElement2(nullptr)
, _subGiantsQuests(nullptr)
, _spinGiantsMonsterMasher(nullptr)
, _spinGiantsBattleChamp(nullptr)
, _spinGiantsChowHound(nullptr)
, _chkGiantsHeroicChallenger(nullptr)
, _chkGiantsArenaArtist(nullptr)
, _spinGiantsElementalist(nullptr)
, _wdGiantsElementalQuest1(nullptr)
, _wdGiantsElementalQuest2(nullptr)
, _spinGiantsIndividualQuest(nullptr)
, _subSwapForceQuests(nullptr)
, _spinSwapForceBadguyBasher(nullptr)
, _spinSwapForceFruitFrontiersman(nullptr)
, _chkSwapForceFlawlessChallenger(nullptr)
, _spinSwapForceTrueGladiator(nullptr)
, _chkSwapForceTotallyMaxedOut(nullptr)
, _spinSwapForceElementalist(nullptr)
, _wdSwapForceElementalQuest1(nullptr)
, _wdSwapForceElementalQuest2(nullptr)
, _spinSwapForceIndividual(nullptr)
, _subUpgrades(nullptr)
, _chkUG_B1(nullptr)
, _chkUG_B2(nullptr)
, _chkUG_B3(nullptr)
, _chkUG_B4(nullptr)
, _cmbUG_Path(nullptr)
, _chkUG_P1U1(nullptr)
, _chkUG_P1U2(nullptr)
, _chkUG_P1U3(nullptr)
, _chkUG_P2U1(nullptr)
, _chkUG_P2U2(nullptr)
, _chkUG_P2U3(nullptr)
, _chkUG_Soulgem(nullptr)
, _chkUG_WowPow(nullptr)
, _lstHeroics(nullptr)
{
	QGridLayout* root = new QGridLayout(this);

	this->_lblToyName = new QLabel(this);
	this->_lblToyName->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
	this->_lblToyName->setText("<h2>Loading... (0/64)</h2>");
	root->addWidget(_lblToyName, 0, 0, 1, 2);

	this->_txtNickname = new QPlainTextEdit(this);
	this->_txtNickname->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	connect(this->_txtNickname, &QPlainTextEdit::textChanged, [this]()
	{
		QString plainText = this->_txtNickname->toPlainText();

		if (this->_tag)
		{
			if (plainText.size() <= 15)
			{
				static constexpr size_t kOneChar          = sizeof(this->_tag->_nickname[0]);
				static constexpr size_t kNicknameCapacity = sizeof(this->_tag->_nickname) - kOneChar;
				static constexpr size_t kQChar            = sizeof(plainText[0]);
				static_assert(kOneChar == kQChar);

				memset(this->_tag->_nickname, 0x00, kNicknameCapacity);
				memcpy(this->_tag->_nickname, plainText.constData(), std::min<size_t>(plainText.size() * sizeof(QChar), kNicknameCapacity));
			}
			else
			{
				plainText.resize(15);
				this->_txtNickname->blockSignals(true);
				this->_txtNickname->setPlainText(plainText);
				QTextCursor cursor = this->_txtNickname->textCursor();
				cursor.setPosition(15);
				this->_txtNickname->setTextCursor(cursor);
				this->_txtNickname->blockSignals(false);
			}
		}

		const QMargins contentMargins = this->_txtNickname->contentsMargins();
		const qreal documentMargin    = this->_txtNickname->document()->documentMargin();

		QSize size = this->_txtNickname->fontMetrics().size(0, plainText);
		this->_txtNickname->setFixedHeight(size.height() + contentMargins.top() + contentMargins.bottom() + documentMargin + documentMargin);
	});
	this->_txtNickname->setPlainText("");
	root->addWidget(_txtNickname, 0, 2, 1, 2);

	uint32_t basicRow = root->rowCount();

	this->_spinMoney = new QSpinBox(this);
	this->_spinMoney->setRange(0, kMoneyCap);
	connect(this->_spinMoney, &QSpinBox::valueChanged, [this](int newMoney)
	{
		this->_tag->_coins = newMoney;
	});
	root->addWidget(new QLabel(tr("Money"), this), basicRow + 0, 0);
	root->addWidget(this->_spinMoney, basicRow + 0, 1);

	this->_spinExp = new QSpinBox(this);
	this->_spinExp->setRange(0, kExperienceLevel20);
	connect(this->_spinExp, &QSpinBox::valueChanged, [this](int newExp)
	{
		this->_tag->_exp = newExp;
		this->updateLevelNumber();
	});
	root->addWidget(new QLabel(tr("Experience"), this), basicRow + 1, 0);
	root->addWidget(this->_spinExp, basicRow + 1, 1);

	this->_cmbHat = new QComboBox(this);
	for(int i = 0; i <= kTfbSpyroTag_Hat_MAX; i++)
	{
		this->_cmbHat->addItem(tr(hatNames_en[i]));
	}
	connect(this->_cmbHat, &QComboBox::currentIndexChanged, [this](int newIndex)
	{
		this->_tag->_hatType = (kTfbSpyroTag_HatType)newIndex;
	});
	root->addWidget(new QLabel(tr("Hat"), this), basicRow + 2, 0);
	root->addWidget(this->_cmbHat, basicRow + 2, 1);

	this->_cmbTrinket = new QComboBox(this);
	for(int i = 0; i <= kTfbSpyroTag_Trinket_MAX; i++)
	{
		this->_cmbTrinket->addItem(tr(trinketNames_en[i]));
	}
	connect(this->_cmbTrinket, &QComboBox::currentIndexChanged, [this](int newIndex)
	{
		this->_tag->_trinketType = static_cast<kTfbSpyroTag_TrinketType>(newIndex);
	});
	root->addWidget(new QLabel(tr("Trinket"), this), basicRow + 3, 0);
	root->addWidget(this->_cmbTrinket, basicRow + 3, 1);

	this->_spinHeroPoints = new QSpinBox(this);
	this->_spinHeroPoints->setRange(0, 0xFFFF);
	connect(this->_spinHeroPoints, &QSpinBox::valueChanged, [this](int newHeroPoints)
	{
		this->_tag->_heroPoints = newHeroPoints;
	});
	root->addWidget(new QLabel(tr("Hero Level"), this), basicRow + 4, 0);
	root->addWidget(this->_spinHeroPoints, basicRow + 4, 1);

	this->_cmbLevelNumber = new QComboBox(this);
	for (int i = 0; i < kExperienceLevelCount; i++)
	{
		this->_cmbLevelNumber->addItem(QString("Level %1").arg(i+1));
	}
	connect(this->_cmbLevelNumber, &QComboBox::currentIndexChanged, [this](int newIndex)
	{
		this->_tag->_exp = experienceForLevelMap[newIndex];
		this->_spinExp->blockSignals(true);
		this->_spinExp->setValue(this->_tag->_exp);
		this->_spinExp->blockSignals(false);
	});

	this->_lblTimePlayed = new QLabel(tr("Time Played: N/A"), this);
	this->_lblFirstTouched = new QLabel(tr("First Touched: N/A"), this);
	this->_lblRecentlyTouched = new QLabel(tr("Last Touched: N/A"), this);
	this->_lblWebcode = new QLabel(tr("Webcode: N/A"), this);
	root->addWidget(_lblTimePlayed, basicRow + 0, 2);
	root->addWidget(_cmbLevelNumber, basicRow + 1, 2);
	root->addWidget(_lblFirstTouched, basicRow + 2, 2);
	root->addWidget(_lblRecentlyTouched, basicRow + 3, 2);
	root->addWidget(_lblWebcode, basicRow + 4, 2);

	//Quests

	this->_wdGiantsElementalQuest1 = this->_sgInvalidElement1 = new QLabel(tr("Unknown Elemental 1"));
	this->_wdGiantsElementalQuest2 = this->_sgInvalidElement2 = new QLabel(tr("Unknown Elemental 2"));
	this->_wdSwapForceElementalQuest1 = this->_ssfInvalidElement1 = new QLabel(tr("Unknown Elemental 1"));
	this->_wdSwapForceElementalQuest2 = this->_ssfInvalidElement2 = new QLabel(tr("Unknown Elemental 2"));

	//TODO: Center the quest headers
	uint32_t questStart = root->rowCount();
	initGiantsQuests();
	root->addWidget(new QLabel(tr("<h3>Giants Quests</h3>")), questStart, 0, Qt::AlignLeft | Qt::AlignBottom);
	root->addLayout(_subGiantsQuests, questStart + 1, 0);

	initUpgrades();
	root->addWidget(new QLabel(tr("<h3>Upgrades</h3>")), questStart, 1, Qt::AlignLeft | Qt::AlignBottom);
	root->addLayout(_subUpgrades, questStart + 1, 1);

	initSwapForceQuests();
	root->addWidget(new QLabel(tr("<h3>Swap Force Quests</h3>")), questStart, 2, Qt::AlignLeft | Qt::AlignBottom);
	root->addLayout(_subSwapForceQuests, questStart + 1, 2);

	this->_lstHeroics = new QListWidget(this);
	for (uint i = 0; i < heroicsNames.size(); i++)
	{
		this->_lstHeroics->addItem(heroicsNames[i]);
		QListWidgetItem* item = this->_lstHeroics->item(this->_lstHeroics->count() - 1);
		item->setData(Qt::UserRole, i);
		item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
		item->setCheckState(Qt::Unchecked);
	}
	connect(this->_lstHeroics, &QListWidget::itemChanged, [this](QListWidgetItem* item)
	{
		int32_t index = item->data(Qt::UserRole).toInt();
		this->_tag->SetHeroic(index, item->checkState() == Qt::Checked);
	});
	root->addWidget(new QLabel(tr("<h3>Heroics</h3>"), this), questStart, 3);
	root->addWidget(this->_lstHeroics, questStart + 1, 3, 1, std::max<int32_t>(std::max<int32_t>(this->_subUpgrades->count(), this->_subSwapForceQuests->count()), this->_subGiantsQuests->count()));

	this->_btnMax = new QPushButton("Max", this);
	connect(this->_btnMax, &QPushButton::clicked, [this]()
	{
		this->_tag->_exp        = kExperienceLevel20;
		this->_tag->_heroics    = 0xFFFFFFFFFFFF;
		this->_tag->_heroPoints = 0xFFFF;
		this->_tag->_coins      = 0xFFFF;

		// Set all upgrades
		this->_tag->SetUpgrade(Runes::kUpgradeBase1,              true);
		this->_tag->SetUpgrade(Runes::kUpgradeBase2,              true);
		this->_tag->SetUpgrade(Runes::kUpgradeBase3,              true);
		this->_tag->SetUpgrade(Runes::kUpgradeBase4,              true);
		this->_tag->SetUpgrade(Runes::kUpgradePathChoiceMade,     true);
		this->_tag->SetUpgrade(Runes::kUpgradeActivePathUpgrade1, true);
		this->_tag->SetUpgrade(Runes::kUpgradeActivePathUpgrade2, true);
		this->_tag->SetUpgrade(Runes::kUpgradeActivePathUpgrade3, true);
		this->_tag->SetUpgrade(Runes::kUpgradeAltPathUpgrade1,    true);
		this->_tag->SetUpgrade(Runes::kUpgradeAltPathUpgrade2,    true);
		this->_tag->SetUpgrade(Runes::kUpgradeAltPathUpgrade3,    true);
		this->_tag->SetUpgrade(Runes::kUpgradeSoulgem,            true);
		this->_tag->SetUpgrade(Runes::kUpgradeWowPow,             true);

		this->_tag->_giantsQuests[0] = 0xFFFF;
		this->_tag->_giantsQuests[1] = 0xFFFF;
		this->_tag->_giantsQuests[2] = 0xFFFF;
		this->_tag->_giantsQuests[3] = 0xFFFF;
		this->_tag->_giantsQuests[4] = 0xFFFF;
		this->_tag->_giantsQuests[5] = 0xFFFF;
		this->_tag->_giantsQuests[6] = 0xFFFF;
		this->_tag->_giantsQuests[7] = 0xFFFF;
		this->_tag->_giantsQuests[8] = 0xFFFF;

		this->_tag->_swapforceQuests[0] = 0xFFFF;
		this->_tag->_swapforceQuests[1] = 0xFFFF;
		this->_tag->_swapforceQuests[2] = 0xFFFF;
		this->_tag->_swapforceQuests[3] = 0xFFFF;
		this->_tag->_swapforceQuests[4] = 0xFFFF;
		this->_tag->_swapforceQuests[5] = 0xFFFF;
		this->_tag->_swapforceQuests[6] = 0xFFFF;
		this->_tag->_swapforceQuests[7] = 0xFFFF;
		this->_tag->_swapforceQuests[8] = 0xFFFF;

		this->_tag->_accoladeRanks[0] = 3;
		this->_tag->_accoladeRanks[1] = 3;

		updateFields();
	});
	root->addWidget(this->_btnMax, basicRow + 0, 3);

	this->_btnSpeedrunMax = new QPushButton("Legal Max", this);
	connect(this->_btnSpeedrunMax, &QPushButton::clicked, [this]()
	{
		this->_tag->_exp        = kExperienceLevel20;

		this->_tag->_heroics = 0;
		switch (this->_tag->getToyYear())
		{
			case eSG_Spyro2011:
				if (this->_tag->_toyType < kTfbSpyroTag_ToyType_PET || this->_tag->_toyType > kTfbSpyroTag_ToyType_PET_MAX)
				{
					// Excludes 
					// - 6 unused heroics
					this->_tag->_heroics = 0xFFC0FFFFFFFFFF;
				}
				break;
			case eSG_Giants2012:
				// Excludes 
				// - Stop, Sheep Thieves!
				// - Pod Gauntlet
				// - Spell Punked!
				// - You've Stolen my Hearts!
				// - Operation: Sheep Freedom
				// - 6 unused heroics
				this->_tag->_heroics    = 0xFFC0FFF5BFEF7F;
				break;
			default:
				break;
		}
		this->_tag->_heroPoints = 999;
		this->_tag->_coins      = 0xFFFF;

		// Set all upgrades
		this->_tag->SetUpgrade(Runes::kUpgradeBase1,              true);
		this->_tag->SetUpgrade(Runes::kUpgradeBase2,              true);
		this->_tag->SetUpgrade(Runes::kUpgradeBase3,              true);
		this->_tag->SetUpgrade(Runes::kUpgradeBase4,              true);
		this->_tag->SetUpgrade(Runes::kUpgradePathChoiceMade,     true);
		this->_tag->SetUpgrade(Runes::kUpgradeActivePathUpgrade1, true);
		this->_tag->SetUpgrade(Runes::kUpgradeActivePathUpgrade2, true);
		this->_tag->SetUpgrade(Runes::kUpgradeActivePathUpgrade3, true);
		this->_tag->SetUpgrade(Runes::kUpgradeAltPathUpgrade1,    true);
		this->_tag->SetUpgrade(Runes::kUpgradeAltPathUpgrade2,    true);
		this->_tag->SetUpgrade(Runes::kUpgradeAltPathUpgrade3,    true);
		this->_tag->SetUpgrade(Runes::kUpgradeSoulgem,            true);
		this->_tag->SetUpgrade(Runes::kUpgradeWowPow,             true);

		memset(this->_tag->_giantsQuests,    0x00, sizeof(this->_tag->_giantsQuests));
		memset(this->_tag->_swapforceQuests, 0x00, sizeof(this->_tag->_swapforceQuests));
		memset(this->_tag->_accoladeRanks,   0x00, sizeof(this->_tag->_accoladeRanks));
		switch (this->_tag->getToyYear())
		{
		case eSG_Spyro2011:
		case eSG_Giants2012:
			this->_tag->_giantsQuests[0] = 0xFFFF;
			this->_tag->_giantsQuests[1] = 0xFFFF;
			this->_tag->_giantsQuests[2] = 0xFFFF;
			this->_tag->_giantsQuests[3] = 0xFFFF;
			this->_tag->_giantsQuests[4] = 0xFFFF;
			this->_tag->_giantsQuests[5] = 0xFFFF;
			this->_tag->_giantsQuests[6] = 0xFFFF;
			this->_tag->_giantsQuests[7] = 0xFFFF;
			this->_tag->_giantsQuests[8] = 0xFFFF;
			this->_tag->_accoladeRanks[0] = 3;
			[[fallthrough]];
		case eSG_Shapeshifters2013:
			this->_tag->_swapforceQuests[0] = 0xFFFF;
			this->_tag->_swapforceQuests[1] = 0xFFFF;
			this->_tag->_swapforceQuests[2] = 0xFFFF;
			this->_tag->_swapforceQuests[3] = 0xFFFF;
			this->_tag->_swapforceQuests[4] = 0xFFFF;
			this->_tag->_swapforceQuests[5] = 0xFFFF;
			this->_tag->_swapforceQuests[6] = 0xFFFF;
			this->_tag->_swapforceQuests[7] = 0xFFFF;
			this->_tag->_swapforceQuests[8] = 0xFFFF;
			this->_tag->_accoladeRanks[1] = 3;
			break;
		default:
			break;
		}

		updateFields();
	});
	root->addWidget(this->_btnSpeedrunMax, basicRow + 1, 3);

	// Hardcoded cos cry
	root->setColumnMinimumWidth(0, 224);
	root->setColumnMinimumWidth(1, 224);
	root->setColumnMinimumWidth(2, 224);
	root->setColumnMinimumWidth(3, 128);
	setLayout(root);
}


//=============================================================================
// ~FigureTabWidget: Destructor for the FigureTabWidget.
//=============================================================================
FigureTabWidget::~FigureTabWidget()
{
	if (_tag)
	{
		delete _tag;
	}
}


//=============================================================================
// Initialize: Assigns the loaded tag to this figure and sets things up
//=============================================================================
void FigureTabWidget::Initialize(Runes::PortalTag* tag)
{
	_tag = tag;

	if (_tag->_rfidTag->fromFigure())
	{
		backupFigure();
	}

	updateFields();

	ESkylandersGame game;
	bool fullAltDeco;
	bool repose;
	bool lightcore;
	kTfbSpyroTag_DecoID decoId;
	_tag->DecodeSubtype(&game, &fullAltDeco, &repose, &lightcore, &decoId);
	if (game >= eSG_Skylanders2016 && _tag->_toyType != 699)
	{
		// Throw a warning to let the user know that this may irreversably destroy their figure.

		if (_tag->_rfidTag->fromFigure())
		{
			QMessageBox::warning(
				this,
				"Imaginators Figure Detected!",
				"<h1>Warning!</h1>\n\n"
				"Imaginators figures are digitally signed in such a way that we are not able to resign.\n"
				"it's possible that Runes will overwrite this signature, <b>permanently</b> corrupting the figure if you don't have a backup.\n"
				"Saving is therefore disabled, you can edit Senseis using the raw dump file, however you must ensure you make plenty of backups of your dump files\n"
				"I, NefariousTechSupport, am <b>not</b> responsible for any figures that are broken",
				QMessageBox::StandardButton::Ok,
				QMessageBox::StandardButton::NoButton
			);
		}
		else
		{
			QMessageBox::warning(
				this,
				"Imaginators Figure Detected!",
				"<h1>Warning!</h1>\n\n"
				"Imaginators figures are digitally signed in such a way that we are not able to resign.\n"
				"it's possible that Runes will overwrite this signature, <b>permanently</b> corrupting the figure if you don't have a backup.\n"
				"<h1>Proceed with caution and keep plenty of backups!!!!</h1>\n"
				"I, NefariousTechSupport, am <b>not</b> responsible for any figures that are broken",
				QMessageBox::StandardButton::Ok,
				QMessageBox::StandardButton::NoButton
			);
		}
	}
}


//=============================================================================
// UpdateProgress: Updates the loading progress text
//=============================================================================
void FigureTabWidget::UpdateProgress(uint8_t progress)
{
	if (_tag == nullptr)
	{
		this->_lblToyName->setText(QString("<h2>Loading... (%1/64)</h2>").arg(progress));
	}
}


//=============================================================================
// StartSave: Begin saving figure
//=============================================================================
void FigureTabWidget::StartSave(QString& path, bool& writeToFigure)
{
	writeToFigure = false;
	if (!_tag)
	{
		return;
	}

	saveFigure(path, writeToFigure);

	if (!_tag->_rfidTag->fromFigure())
	{
		writeToFigure = false;
	}


	ESkylandersGame game;
	bool fullAltDeco;
	bool repose;
	bool lightcore;
	kTfbSpyroTag_DecoID decoId;
	_tag->DecodeSubtype(&game, &fullAltDeco, &repose, &lightcore, &decoId);

	// Do not write to Imaginators figures
	writeToFigure &= game < eSG_Skylanders2016 || _tag->_toyType == 699;
}


//=============================================================================
// FigureWriteBegan: Block UI since we're writing data to figure
//=============================================================================
void FigureTabWidget::FigureWriteBegan()
{
	_lblToyName->setText(tr("<h2>Writing...</h2>"));

	setDisabled(true);
}


//=============================================================================
// FigureWriteEnded: Unblock UI since we're done writing data to figure
//=============================================================================
void FigureTabWidget::FigureWriteEnded()
{
	setDisabled(false);

	updateFields();
}


//=============================================================================
// macros for defining elemental quest inputs easier.
//=============================================================================
#define defineElementalSpinQuest(form, generic, questGame, field, index, max, name) \
	QSpinBox* field = new QSpinBox(); \
	this->generic = field; \
	field->setRange(0, max); \
	field->setValue(this->_tag->questGame[index]); \
	connect(field, &QSpinBox::valueChanged, [this](int newValue) \
	{ \
		this->_tag->questGame[index] = newValue; \
	}); \
	this->form->insertRow(index, tr(name), this->generic);
#define defineElementalCheckQuest(form, generic, questGame, field, index, name) \
	QCheckBox* field = new QCheckBox(); \
	this->generic = field; \
	field->setChecked(intToChecked(this->_tag->questGame[index])); \
	connect(field, &QCheckBox::checkStateChanged, [this](Qt::CheckState newState) \
	{ \
		this->_tag->questGame[index] = newState == Qt::Checked ? 1 : 0; \
	}); \
	this->form->insertRow(index, tr(name), this->generic);


//=============================================================================
// updateFields: Update the input fields with data from the figure.
//=============================================================================
void FigureTabWidget::updateFields()
{
	// Update the title of the widget with the figure name
	Runes::FigureToyData* figure = Runes::ToyDataManager::getInstance()->LookupCharacter(this->_tag->_toyType);
	if(figure != nullptr)
	{
		Runes::VariantIdentifier* variant = figure->LookupVariant(this->_tag->_subType);
		std::string toyName = std::string();
		if(variant == nullptr)
		{
			toyName = figure->_toyName.get();
		}
		else if(variant->_toyName.get() == "null")
		{
			toyName = variant->_variantText.get() + " " + figure->_toyName.get();
		}
		else
		{
			toyName = variant->_variantText.get() + " " + variant->_toyName.get();
		}
		this->_lblToyName->setText(tr(("<h2>" + toyName + "</h2>").c_str()));   //This is probably bad

		this->_txtNickname->setPlainText(QString(this->_tag->_nickname));

		// Update the time played

		this->_lblTimePlayed->setText(QString("Time Played: %1h %2m %3s").arg(
			QString::number(this->_tag->_cumulativeTime / 3600),
			QString::number((this->_tag->_cumulativeTime % 3600) / 60),
			QString::number(this->_tag->_cumulativeTime % 60)
		));

		// Update the level number

		updateLevelNumber();

		// Update the first used time

		this->_lblFirstTouched->setText(QString("First Touched: %1-%2-%3 %4:%5").arg(
			QString::number(this->_tag->_firstUsed._year).rightJustified(4, '0'),
			QString::number(this->_tag->_firstUsed._month).rightJustified(2, '0'),
			QString::number(this->_tag->_firstUsed._day).rightJustified(2, '0'),
			QString::number(this->_tag->_firstUsed._hour).rightJustified(2, '0'),
			QString::number(this->_tag->_firstUsed._minute).rightJustified(2, '0')
		));

		// Update the last used time

		this->_lblRecentlyTouched->setText(QString("Last Touched: %1-%2-%3 %4:%5").arg(
			QString::number(this->_tag->_recentlyUsed._year).rightJustified(4, '0'),
			QString::number(this->_tag->_recentlyUsed._month).rightJustified(2, '0'),
			QString::number(this->_tag->_recentlyUsed._day).rightJustified(2, '0'),
			QString::number(this->_tag->_recentlyUsed._hour).rightJustified(2, '0'),
			QString::number(this->_tag->_recentlyUsed._minute).rightJustified(2, '0')
		));

		// Update webcode

		this->_lblWebcode->setText(QString("Webcode: %1").arg(
			tr(this->_tag->_webCode)
		));

		// Update which elemental quest input to use

		this->_subGiantsQuests->removeRow(this->_wdGiantsElementalQuest1);
		this->_subGiantsQuests->removeRow(this->_wdGiantsElementalQuest2);
		this->_subSwapForceQuests->removeRow(this->_wdSwapForceElementalQuest1);
		this->_subSwapForceQuests->removeRow(this->_wdSwapForceElementalQuest2);
		switch(figure->_element)
		{
			case eET_Earth:
				{
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest1, _giantsQuests, gqEarthStonesmith, 6, 25, "Stonesmith");
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest2, _giantsQuests, gqEarthWrecker, 7, 25, "Wrecker");
					defineElementalCheckQuest(_subSwapForceQuests, _wdSwapForceElementalQuest1, _swapforceQuests, ssfqEarthSaviorOfTheLand, 6, "Savior of the Land");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest2, _swapforceQuests, ssfqEarthUnearther, 7, 25, "Unearther");
				}
				break;
			case eET_Water:
				{
					defineElementalCheckQuest(_subGiantsQuests, _wdGiantsElementalQuest1, _giantsQuests, gqWaterExtinguisher, 6, "Extinguisher");
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest2, _giantsQuests, gqWaterWaterfall, 7, 25, "Waterfall");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest1, _swapforceQuests, ssfqWaterExtinguisher, 6, 25, "Extinguisher");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest2, _swapforceQuests, ssfqWaterAFishIonado, 7, 25, "A-Fish-Ionado");
				}
				break;
			case eET_Air:
				{
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest2, _giantsQuests, gqAirFromAbove, 6, 25, "From Above");
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest1, _giantsQuests, gqAirSkylooter, 7, 500, "Skylooter");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest1, _swapforceQuests, ssfqAirGeronimo, 6, 250, "Geronimo!");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest2, _swapforceQuests, ssfqAirSkylooter, 7, 500, "Skylooter");
				}
				break;
			case eET_Fire:
				{
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest1, _giantsQuests, gqFireBombardier, 6, 25, "Bombardier");
					defineElementalCheckQuest(_subGiantsQuests, _wdGiantsElementalQuest2, _giantsQuests, gqFireSteamer, 7, "Steamer");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest1, _swapforceQuests, ssfqFireMegaMelter, 6, 25, "Mega Melter");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest2, _swapforceQuests, ssfqFireBombardier, 7, 30, "Bombardier");
				}
				break;
			case eET_Life:
				{
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest1, _giantsQuests, gqLifeFullyStocked, 6, 250, "Fully Stocked");
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest2, _giantsQuests, gqLifeMelonMaestro, 7, 200, "Melon Maestro");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest1, _swapforceQuests, ssfqLifeDefenderOfLife, 6, 25, "Defender of Life");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest2, _swapforceQuests, ssfqLifeFullyStocked, 7, 250, "Fully Stocked");
				}
				break;
			case eET_Death:
				{
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest2, _giantsQuests, gqUndeadBossedAround, 6, 3, "Bossed Around");
					defineElementalCheckQuest(_subGiantsQuests, _wdGiantsElementalQuest1, _giantsQuests, gqUndeadByAThread, 7, "By a Thread");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest1, _swapforceQuests, ssfqUndeadWitherer, 6, 25, "Witherer");
					defineElementalCheckQuest(_subSwapForceQuests, _wdSwapForceElementalQuest2, _swapforceQuests, ssfqUndeadBackFromTheBrink, 7, "Back from the Brink");
				}
				break;
			case eET_Magic:
				{
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest1, _giantsQuests, gqMagicPuzzlePower, 6, 25, "Puzzle Power");
					defineElementalCheckQuest(_subGiantsQuests, _wdGiantsElementalQuest2, _giantsQuests, gqMagicWarpWhomper, 7, "Warp Whomper");
					defineElementalCheckQuest(_subSwapForceQuests, _wdSwapForceElementalQuest1, _swapforceQuests, ssfqMagicPuzzlePower, 6, "Puzzle Power");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest2, _swapforceQuests, ssfqMagicMageRivalry, 7, 25, "Mage Rivalry");
				}
				break;
			case eET_Tech:
				{
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest1, _giantsQuests, gqTechMagicIsntMight, 6, 50, "Magic Isn't Might");
					defineElementalSpinQuest(_subGiantsQuests, _wdGiantsElementalQuest2, _giantsQuests, gqTechCracker, 7, 25, "Cracker");
					defineElementalCheckQuest(_subSwapForceQuests, _wdSwapForceElementalQuest1, _swapforceQuests, ssfqTechOutTeched, 6, "Out-Teched");
					defineElementalSpinQuest(_subSwapForceQuests, _wdSwapForceElementalQuest2, _swapforceQuests, ssfqTechProblemSolver, 7, 25, "Problem Solver");
				}
				break;
			default:
				this->_wdGiantsElementalQuest1 = new QLabel(tr("N/A"));
				this->_wdGiantsElementalQuest2 = new QLabel(tr("N/A"));
				this->_wdSwapForceElementalQuest1 = new QLabel(tr("N/A"));
				this->_wdSwapForceElementalQuest2 = new QLabel(tr("N/A"));
				this->_subGiantsQuests->insertRow(6, tr("Elemental 1"), this->_wdGiantsElementalQuest1);
				this->_subGiantsQuests->insertRow(7, tr("Elemental 2"), this->_wdGiantsElementalQuest2);
				this->_subSwapForceQuests->insertRow(6, tr("Elemental 1"), this->_wdSwapForceElementalQuest1);
				this->_subSwapForceQuests->insertRow(7, tr("Elemental 2"), this->_wdSwapForceElementalQuest2);
				break;
		}
		this->_wdGiantsElementalQuest1->setVisible(true);
		this->_wdGiantsElementalQuest2->setVisible(true);
		this->_cmbGiantsQuestRank->setCurrentIndex(this->_tag->_accoladeRanks[0]);
		this->_cmbSwapForceQuestRank->setCurrentIndex(this->_tag->_accoladeRanks[1]);
	}
	else
	{
		this->_lblToyName->setText(
			QString("<h2>Character ID %1, Var ID %2</h2>")
			.arg(static_cast<uint16_t>(this->_tag->_toyType))
			.arg(static_cast<uint16_t>(this->_tag->_subType))
		);
	}

	// Basic inputs

	this->_spinExp->setValue(this->_tag->_exp);
	this->_spinMoney->setValue(this->_tag->_coins);
	this->_spinHeroPoints->setValue(this->_tag->_heroPoints);
	this->_cmbHat->setCurrentIndex(this->_tag->_hatType);
	this->_cmbTrinket->setCurrentIndex(this->_tag->_trinketType);

	// Update the quest fields for giants

	this->_spinGiantsMonsterMasher->setValue(this->_tag->_giantsQuests[0]);
	this->_spinGiantsBattleChamp->setValue(this->_tag->_giantsQuests[1]);
	this->_spinGiantsChowHound->setValue(this->_tag->_giantsQuests[2]);
	this->_chkGiantsHeroicChallenger->setCheckState(intToChecked(this->_tag->_giantsQuests[3]));
	this->_chkGiantsArenaArtist->setCheckState(intToChecked(this->_tag->_giantsQuests[4]));
	this->_spinGiantsElementalist->setValue(this->_tag->_giantsQuests[5]);
	this->_spinGiantsIndividualQuest->setValue(this->_tag->_giantsQuests[8]);

	// Update the quest fields for swap force

	this->_spinSwapForceBadguyBasher->setValue(this->_tag->_swapforceQuests[0]);
	this->_spinSwapForceFruitFrontiersman->setValue(this->_tag->_swapforceQuests[1]);
	this->_chkSwapForceFlawlessChallenger->setCheckState(intToChecked(this->_tag->_giantsQuests[2]));
	this->_spinSwapForceTrueGladiator->setValue(this->_tag->_swapforceQuests[3]);
	this->_chkSwapForceTotallyMaxedOut->setCheckState(intToChecked(this->_tag->_giantsQuests[4]));
	this->_spinSwapForceElementalist->setValue(this->_tag->_swapforceQuests[5]);
	this->_spinSwapForceIndividual->setValue(this->_tag->_swapforceQuests[8]);

	// Update the upgrade fields

	bool choiceMade = _tag->GetUpgrade(Runes::kUpgradePathChoiceMade);
	Runes::UpgradePath selectedPath = static_cast<Runes::UpgradePath>(_tag->GetUpgrade(Runes::kUpgradeSelectedPath));
	_cmbUG_Path->setCurrentIndex(choiceMade ? (selectedPath + 1) : 0);

	_chkUG_B1->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradeBase1)));
	_chkUG_B2->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradeBase2)));
	_chkUG_B3->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradeBase3)));
	_chkUG_B4->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradeBase4)));

	_chkUG_P1U1->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradePath1Upgrade1)));
	_chkUG_P1U2->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradePath1Upgrade2)));
	_chkUG_P1U3->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradePath1Upgrade3)));
	_chkUG_P2U1->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradePath2Upgrade1)));
	_chkUG_P2U2->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradePath2Upgrade2)));
	_chkUG_P2U3->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradePath2Upgrade3)));

	_chkUG_Soulgem->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradeSoulgem)));
	_chkUG_WowPow->setCheckState(intToChecked(_tag->GetUpgrade(Runes::kUpgradeWowPow)));

	const bool isSwapForcePart = this->_tag->isSwapForcePart();
	_subUpgrades->setRowVisible(3,  !isSwapForcePart); // Base 4
	_subUpgrades->setRowVisible(7,  !isSwapForcePart); // Path 1 Upgrade 3
	_subUpgrades->setRowVisible(10, !isSwapForcePart); // Path 2 Upgrade 3
	_subUpgrades->setRowVisible(12, !isSwapForcePart); // Wow Pow

	// Update heroic challenges

	for (int32_t i = 0; i < _lstHeroics->count(); i++)
	{
		QListWidgetItem* item = _lstHeroics->item(i);
		item->setCheckState(_tag->GetHeroic(i) ? Qt::Checked : Qt::Unchecked);
	}
}


//=============================================================================
// updateLevelNumber: Set level number on UI
//=============================================================================
void FigureTabWidget::updateLevelNumber()
{
	this->_cmbLevelNumber->blockSignals(true);
	this->_cmbLevelNumber->setCurrentIndex(this->_tag->ComputeLevel()-1);
	this->_cmbLevelNumber->blockSignals(false);
}


//=============================================================================
// macros for defining base quest inputs easier.
//=============================================================================
#define defineSpinQuest(questGame, field, index, max) \
	this->field = new QSpinBox(); \
	this->field->setRange(0, max); \
	connect(this->field, &QSpinBox::valueChanged, [this](int newValue) \
	{ \
		this->_tag->questGame[index] = newValue; \
	});
#define defineCheckQuest(questGame, field, index) \
	this->field = new QCheckBox(); \
	connect(this->field, &QCheckBox::checkStateChanged, [this](Qt::CheckState newState) \
	{ \
		this->_tag->questGame[index] = newState == Qt::Checked ? 1 : 0; \
	});


//=============================================================================
// initGiantsQuests: Initialize the ui widgets for giants quests.
//=============================================================================
void FigureTabWidget::initGiantsQuests()
{
	_subGiantsQuests = new QFormLayout();
	defineSpinQuest(_giantsQuests, _spinGiantsMonsterMasher, 0, 1000);
	defineSpinQuest(_giantsQuests, _spinGiantsBattleChamp, 1, 10);
	defineSpinQuest(_giantsQuests, _spinGiantsChowHound, 2, 50);
	defineCheckQuest(_giantsQuests, _chkGiantsHeroicChallenger, 3);
	defineCheckQuest(_giantsQuests, _chkGiantsArenaArtist, 4);
	defineSpinQuest(_giantsQuests, _spinGiantsElementalist, 5, 7500);
	defineSpinQuest(_giantsQuests, _spinGiantsIndividualQuest, 8, 0xFFFF);

	this->_cmbGiantsQuestRank = new QComboBox();
	this->_cmbGiantsQuestRank->addItem("None");
	this->_cmbGiantsQuestRank->addItem("Bronze");
	this->_cmbGiantsQuestRank->addItem("Silver");
	this->_cmbGiantsQuestRank->addItem("Gold");
	connect(this->_cmbGiantsQuestRank, &QComboBox::currentIndexChanged, [this](int newIndex)
	{
		this->_tag->_accoladeRanks[0] = newIndex;
	});

	_subGiantsQuests->addRow(tr("Monster Masher"), this->_spinGiantsMonsterMasher);
	_subGiantsQuests->addRow(tr("Battle Champ"), this->_spinGiantsBattleChamp);
	_subGiantsQuests->addRow(tr("Chow Hound"), this->_spinGiantsChowHound);
	_subGiantsQuests->addRow(tr("Heroic Challenger"), this->_chkGiantsHeroicChallenger);
	_subGiantsQuests->addRow(tr("Arena Artist"), this->_chkGiantsArenaArtist);
	_subGiantsQuests->addRow(tr("Elementalist"), this->_spinGiantsElementalist);
	_subGiantsQuests->addRow(tr("Elemental Quest 1"), this->_sgInvalidElement1);
	_subGiantsQuests->addRow(tr("Elemental Quest 2"), this->_sgInvalidElement2);
	_subGiantsQuests->addRow(tr("Individual Quest"), this->_spinGiantsIndividualQuest);

	_subGiantsQuests->addRow(tr("Rank"), this->_cmbGiantsQuestRank);
}


//=============================================================================
// initSwapForceQuests: Initialize the ui widgets for swap force quests.
//=============================================================================
void FigureTabWidget::initSwapForceQuests()
{
	_subSwapForceQuests = new QFormLayout();
	defineSpinQuest(_swapforceQuests, _spinSwapForceBadguyBasher, 0, 1000);
	defineSpinQuest(_swapforceQuests, _spinSwapForceFruitFrontiersman, 1, 15);
	defineCheckQuest(_swapforceQuests, _chkSwapForceFlawlessChallenger, 2);
	defineSpinQuest(_swapforceQuests, _spinSwapForceTrueGladiator, 3, 10);
	defineCheckQuest(_swapforceQuests, _chkSwapForceTotallyMaxedOut, 4);
	defineSpinQuest(_swapforceQuests, _spinSwapForceElementalist, 5, 7500);
	defineSpinQuest(_swapforceQuests, _spinSwapForceIndividual, 8, 0xFFFF);

	this->_cmbSwapForceQuestRank = new QComboBox();
	this->_cmbSwapForceQuestRank->addItem("None");
	this->_cmbSwapForceQuestRank->addItem("Bronze");
	this->_cmbSwapForceQuestRank->addItem("Silver");
	this->_cmbSwapForceQuestRank->addItem("Gold");
	connect(this->_cmbSwapForceQuestRank, &QComboBox::currentIndexChanged, [this](int newIndex)
	{
		this->_tag->_accoladeRanks[1] = newIndex;
	});

	_subSwapForceQuests->addRow(tr("Badguy Basher"), this->_spinSwapForceBadguyBasher);
	_subSwapForceQuests->addRow(tr("Fruit Frontiersman"), this->_spinSwapForceFruitFrontiersman);
	_subSwapForceQuests->addRow(tr("Flawless Challenger"), this->_chkSwapForceFlawlessChallenger);
	_subSwapForceQuests->addRow(tr("True Gladiator"), this->_spinSwapForceTrueGladiator);
	_subSwapForceQuests->addRow(tr("Totally Maxed Out"), this->_chkSwapForceTotallyMaxedOut);
	_subSwapForceQuests->addRow(tr("Elementalist"), this->_spinSwapForceElementalist);
	_subSwapForceQuests->addRow(tr("Elemental Quest 1"), this->_ssfInvalidElement1);
	_subSwapForceQuests->addRow(tr("Elemental Quest 2"), this->_ssfInvalidElement2);
	_subSwapForceQuests->addRow(tr("Individual Quest"), this->_spinSwapForceIndividual);

	_subSwapForceQuests->addRow(tr("Rank"), this->_cmbSwapForceQuestRank);
}


//=============================================================================
// macros for defining upgrade checkboxes.
//=============================================================================
#define defineCheckUpgrade(field, upgrade) \
	do \
	{ \
		this->field = new QCheckBox(); \
		connect(this->field, &QCheckBox::checkStateChanged, [this](Qt::CheckState newState) \
		{ \
			this->_tag->SetUpgrade(upgrade, newState == Qt::Checked); \
		}); \
	} while (false)


//=============================================================================
// initUpgrades: Initialize the ui widgets for upgrades.
//=============================================================================
void FigureTabWidget::initUpgrades()
{
	_subUpgrades = new QFormLayout();

	defineCheckUpgrade(_chkUG_B1,      Runes::kUpgradeBase1);
	defineCheckUpgrade(_chkUG_B2,      Runes::kUpgradeBase2);
	defineCheckUpgrade(_chkUG_B3,      Runes::kUpgradeBase3);
	defineCheckUpgrade(_chkUG_B4,      Runes::kUpgradeBase4);
	defineCheckUpgrade(_chkUG_P1U1,    Runes::kUpgradePath1Upgrade1);
	defineCheckUpgrade(_chkUG_P1U2,    Runes::kUpgradePath1Upgrade2);
	defineCheckUpgrade(_chkUG_P1U3,    Runes::kUpgradePath1Upgrade3);
	defineCheckUpgrade(_chkUG_P2U1,    Runes::kUpgradePath2Upgrade1);
	defineCheckUpgrade(_chkUG_P2U2,    Runes::kUpgradePath2Upgrade2);
	defineCheckUpgrade(_chkUG_P2U3,    Runes::kUpgradePath2Upgrade3);
	defineCheckUpgrade(_chkUG_Soulgem, Runes::kUpgradeSoulgem);
	defineCheckUpgrade(_chkUG_WowPow,  Runes::kUpgradeWowPow);

	_cmbUG_Path = new QComboBox(this);
	_cmbUG_Path->addItem(tr("None"));
	_cmbUG_Path->addItem(tr("Primary"));
	_cmbUG_Path->addItem(tr("Secondary"));
	
	connect(_cmbUG_Path, &QComboBox::currentIndexChanged, [this](int newIndex)
	{
		uint8_t choiceMade = newIndex != 0;
		uint8_t oldPath = this->_tag->GetUpgrade(Runes::kUpgradeSelectedPath);
		uint8_t newPath = newIndex > 0 ? newIndex - 1 : oldPath;

		if (newPath != oldPath && choiceMade)
		{
			// Swap upgrades between paths
			uint8_t active[3] =
			{
				this->_tag->GetUpgrade(Runes::kUpgradeActivePathUpgrade1),
				this->_tag->GetUpgrade(Runes::kUpgradeActivePathUpgrade2),
				this->_tag->GetUpgrade(Runes::kUpgradeActivePathUpgrade3)
			};

			uint8_t inactive[3] =
			{
				this->_tag->GetUpgrade(Runes::kUpgradeAltPathUpgrade1),
				this->_tag->GetUpgrade(Runes::kUpgradeAltPathUpgrade2),
				this->_tag->GetUpgrade(Runes::kUpgradeAltPathUpgrade3)
			};

			this->_tag->SetUpgrade(Runes::kUpgradeAltPathUpgrade1, active[0]);
			this->_tag->SetUpgrade(Runes::kUpgradeAltPathUpgrade2, active[1]);
			this->_tag->SetUpgrade(Runes::kUpgradeAltPathUpgrade3, active[2]);
			this->_tag->SetUpgrade(Runes::kUpgradeActivePathUpgrade1, inactive[0]);
			this->_tag->SetUpgrade(Runes::kUpgradeActivePathUpgrade2, inactive[1]);
			this->_tag->SetUpgrade(Runes::kUpgradeActivePathUpgrade3, inactive[2]);
		}

		this->_tag->SetUpgrade(Runes::kUpgradePathChoiceMade, choiceMade);
		this->_tag->SetUpgrade(Runes::kUpgradeSelectedPath,   newPath);
	});

	_subUpgrades->addRow(tr("Base 1"),           this->_chkUG_B1);
	_subUpgrades->addRow(tr("Base 2"),           this->_chkUG_B2);
	_subUpgrades->addRow(tr("Base 3"),           this->_chkUG_B3);
	_subUpgrades->addRow(tr("Base 4"),           this->_chkUG_B4);
	_subUpgrades->addRow(tr("Path"),             this->_cmbUG_Path);
	_subUpgrades->addRow(tr("Path 1 Upgrade 1"), this->_chkUG_P1U1);
	_subUpgrades->addRow(tr("Path 1 Upgrade 2"), this->_chkUG_P1U2);
	_subUpgrades->addRow(tr("Path 1 Upgrade 3"), this->_chkUG_P1U3);
	_subUpgrades->addRow(tr("Path 2 Upgrade 1"), this->_chkUG_P2U1);
	_subUpgrades->addRow(tr("Path 2 Upgrade 2"), this->_chkUG_P2U2);
	_subUpgrades->addRow(tr("Path 2 Upgrade 3"), this->_chkUG_P2U3);
	_subUpgrades->addRow(tr("Soulgem"),          this->_chkUG_Soulgem);
	_subUpgrades->addRow(tr("Wow Pow"),          this->_chkUG_WowPow);
}


//=============================================================================
// getFigurePath: Get the path for the local figure backup
//=============================================================================
QString FigureTabWidget::getFigurePath(uint32_t serial)
{
	QDir runesDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
	// Make dumps folder
	runesDir.mkpath("dumps");

	return runesDir.absolutePath().append("/dumps/%1.dmp").arg(serial, 1, 16);
}


//=============================================================================
// backup: Backup the loaded figure
//=============================================================================
void FigureTabWidget::backupFigure()
{
	QString dumpFile = getFigurePath(this->_tag->_serial);

	bool backupExists = QFile::exists(dumpFile);

	Runes::VerifyStatus status = this->_tag->Verify();

	if (status == Runes::VerifyStatus::kSuccess || !backupExists)
	{
		this->_tag->_rfidTag->SaveToFile(dumpFile.toUtf8());
	}
	else
	{
		const char* messageBody;
		if (backupExists)
		{
			messageBody = "This figure is corrupt, however, a backup exists.\nWould you like to restore this backup? You will need to press File>Save afterwards.";
		}
		else
		{
			messageBody = "This figure is corrupt, no local backup exists.\nA backup has been created.\nWould you like to recompute checksums? (not guaranteed to work). You will need to pres File>Save afterwards.";
		}

		int result = QMessageBox::warning(
			this,
			tr("This Figure is Corrupt"),
			tr(messageBody),
			QMessageBox::StandardButton::Yes,
			QMessageBox::StandardButton::Ignore
		);

		if (result == QMessageBox::StandardButton::Yes)
		{
			if (backupExists)
			{
				this->_tag->_rfidTag->ReadFromFile(dumpFile.toUtf8());
				this->_tag->StoreTagData();
				this->_tag->StoreHeader();
				this->_tag->StoreMagicMoment();
				this->_tag->StoreRemainingData();
			}
			else
			{
				// Rewrite checksums
				this->_tag->ComputeTagDataChecksums(
					this->_tag->_tagData._crcType6,
					this->_tag->_tagData._crcType3,
					this->_tag->_tagData._crcType2,
					this->_tag->_tagData._crcType1
				);
			}
		}
	}
}


//=============================================================================
// save: Write the loaded figure
//=============================================================================
void FigureTabWidget::saveFigure(QString& path, bool& valid)
{
	valid = false;

	path = getFigurePath(this->_tag->_serial);

	this->_tag->FillRfidTagWithStoredData();

	Runes::VerifyStatus status = this->_tag->Verify();

	if (status == Runes::VerifyStatus::kSuccess)
	{
		this->_tag->_rfidTag->SaveToFile(path.toUtf8());

		Runes::PortalTag testTag = Runes::PortalTag();
		testTag.ReadFromFile(path.toUtf8());
		status = testTag.Verify();
	}

	valid = status == Runes::VerifyStatus::kSuccess;

	// main window manages driver so writing is handled there
}
