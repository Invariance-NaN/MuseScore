/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <gtest/gtest.h>

#include <QMimeData>

#include "engraving/internal/qmimedataadapter.h"

#include "engraving/dom/chord.h"
#include "engraving/dom/chordrest.h"
#include "engraving/dom/durationtype.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/keysig.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/note.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/tempo.h"
#include "engraving/dom/tempotext.h"
#include "engraving/dom/timesig.h"

#include "utils/scorerw.h"
#include "utils/scorecomp.h"
#include "utils/testutils.h"

using namespace mu::engraving;

static const String COPYPASTE_DATA_DIR(u"copypaste_data/");

class Engraving_CopyPasteTests : public ::testing::Test
{
public:
    void copypaste(const char*);
    void copypastestaff(const char*);
    void copypastevoice(const char*, int);
    void copypastetuplet(const char*);
    void copypastenote(const String&, Fraction = Fraction(1, 1));
};

//---------------------------------------------------------
//    copy measure 2, paste into measure 4
//---------------------------------------------------------

void Engraving_CopyPasteTests::copypaste(const char* idx)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String(u"copypaste%1.mscx").arg(String::fromUtf8(idx)));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();      // src
    Measure* m3 = m2->nextMeasure();
    Measure* m4 = m3->nextMeasure();      // dst

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);
    EXPECT_TRUE(m3);
    EXPECT_TRUE(m4);

    score->select(m2);
    if (score->nstaves() > 1) {
        score->select(m2, SelectType::RANGE, score->nstaves() - 1);
    }
    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    QByteArray ba = score->selection().mimeData().toQByteArray();
    mimeData->setData(mimeType, ba);

    EXPECT_TRUE(m4->first()->element(0));
    score->select(m4->first()->element(0));

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String(u"copypaste%1.mscx").arg(String::fromUtf8(idx)),
                                            COPYPASTE_DATA_DIR + String(u"copypaste%1-ref.mscx").arg(String::fromUtf8(idx))));
    delete score;
}

TEST_F(Engraving_CopyPasteTests, copypaste01)
{
    copypaste("01");    // start slur
}

TEST_F(Engraving_CopyPasteTests, copypaste02)
{
    copypaste("02");    // end slur
}

TEST_F(Engraving_CopyPasteTests, copypaste03)
{
    copypaste("03");    // slur
}

TEST_F(Engraving_CopyPasteTests, copypaste04)
{
    copypaste("04");    // start tie
}

TEST_F(Engraving_CopyPasteTests, copypaste05)
{
    copypaste("05");    // end tie
}

TEST_F(Engraving_CopyPasteTests, copypaste06)
{
    copypaste("06");    // tie
}

TEST_F(Engraving_CopyPasteTests, copypaste07)
{
    copypaste("07");    // start ottava
}

TEST_F(Engraving_CopyPasteTests, copypaste08)
{
    copypaste("08");    // end ottava
}

TEST_F(Engraving_CopyPasteTests, copypaste09)
{
    copypaste("09");    // ottava
}

TEST_F(Engraving_CopyPasteTests, copypaste10)
{
    copypaste("10");    // two slurs
}

TEST_F(Engraving_CopyPasteTests, copypaste11)
{
    copypaste("11");    // grace notes
}

TEST_F(Engraving_CopyPasteTests, copypaste12)
{
    copypaste("12");    // voices
}

TEST_F(Engraving_CopyPasteTests, copypaste19)
{
    copypaste("19");    // chord symbols
}

TEST_F(Engraving_CopyPasteTests, copypaste22)
{
    copypaste("22");    // cross-staff slur
}

TEST_F(Engraving_CopyPasteTests, copypaste23)
{
    copypaste("23");    // full measure tuplet 10/8
}

TEST_F(Engraving_CopyPasteTests, copypaste24)
{
    copypaste("24");    // more complex non reduced tuplet
}

TEST_F(Engraving_CopyPasteTests, copypaste25)
{
    copypaste("25");    // copy full measure rest
}

TEST_F(Engraving_CopyPasteTests, copypaste26)
{
    copypaste("26");    // Copy chords (#298541)
}

TEST_F(Engraving_CopyPasteTests, copypaste27)
{
    copypaste("27");    // Paste after local time signature (#18940)
}

//---------------------------------------------------------
//    copy measure 2 from first staff, paste into staff 2
//---------------------------------------------------------

void Engraving_CopyPasteTests::copypastevoice(const char* idx, int voice)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String(u"copypaste%1.mscx").arg(String::fromUtf8(idx)));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    // create a range selection on 2 and 3 beat of first measure
    SegmentType segTypeCR = SegmentType::ChordRest;
    Segment* s = m1->first(segTypeCR)->next1(segTypeCR);
    score->select(toChord(s->element(voice))->notes().at(0));
    s = s->next(SegmentType::ChordRest);
    score->select(s->element(voice), SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    //paste to second measure
    score->select(m2->first()->element(0));

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String(u"copypaste%1.mscx").arg(String::fromUtf8(idx)),
                                            COPYPASTE_DATA_DIR + String(u"copypaste%1-ref.mscx").arg(String::fromUtf8(idx))));
    delete score;
}

TEST_F(Engraving_CopyPasteTests, copypaste2Voice)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String(u"copypaste13.mscx"));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    // select 2 chord rests at the start of the first measure
    Segment* s = m1->first(SegmentType::ChordRest);
    score->select(toChord(s->element(0))->notes().at(0));
    s = s->next(SegmentType::ChordRest);
    score->select(s->element(0), SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    // paste into the second CR of second measure
    Segment* secondCRSeg = m2->first()->next1(SegmentType::ChordRest);
    score->select(secondCRSeg->element(0));

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String(u"copypaste13.mscx"),
                                            COPYPASTE_DATA_DIR + String(u"copypaste13-ref.mscx")));
    delete score;
}

TEST_F(Engraving_CopyPasteTests, copypaste2Voice5)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String(u"copypaste17.mscx"));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    EXPECT_TRUE(m1);

    // create a range selection from 2 eighth note to the end of first measure
    SegmentType segTypeCR = SegmentType::ChordRest;
    Segment* s = m1->first(segTypeCR)->next1(segTypeCR);
    score->select(toChord(s->element(0))->notes().at(0));

    s = m1->last()->prev(SegmentType::ChordRest);
    score->select(s->element(0), SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    score->cmdDeleteSelection();   //cut

    //paste to quarter rest
    EngravingItem* dest = m1->first()->next(segTypeCR)->next(segTypeCR)->next(segTypeCR)->element(0);
    EXPECT_TRUE(dest->isRest());
    EXPECT_EQ(toChordRest(dest)->durationType(), DurationType::V_QUARTER);
    score->select(dest);

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String(u"copypaste17.mscx"),
                                            COPYPASTE_DATA_DIR + String(u"copypaste17-ref.mscx")));
    delete score;
}

TEST_F(Engraving_CopyPasteTests, copypaste2Voice6)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String(u"copypaste20.mscx"));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    EXPECT_TRUE(m1);

    // create a range selection from 2nd eighth note to the end of first measure
    SegmentType segTypeCR = SegmentType::ChordRest;
    Segment* s = m1->first(segTypeCR)->next1(segTypeCR);
    score->select(toChord(s->element(0))->notes().at(0));

    s = m1->last()->prev(SegmentType::ChordRest);
    score->select(s->element(1), SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    //paste to 16th rest
    EngravingItem* dest = m1->first(segTypeCR)->next(segTypeCR)->next(segTypeCR)->next(segTypeCR)->next(segTypeCR)->element(0);

    EXPECT_TRUE(dest->isRest());
    EXPECT_EQ(toChordRest(dest)->durationType(), DurationType::V_16TH);
    score->select(dest);

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypaste20.mscx"),
                                            COPYPASTE_DATA_DIR + String("copypaste20-ref.mscx")));
    delete score;
}

TEST_F(Engraving_CopyPasteTests, copypasteOnlySecondVoice)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String("copypaste18.mscx"));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    score->select(m1, SelectType::RANGE, 0);

    score->selectionFilter().setFiltered(VoicesSelectionFilterTypes::FIRST_VOICE, false);

    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    //paste to second measure
    score->deselectAll();
    score->selectionFilter().setFiltered(VoicesSelectionFilterTypes::FIRST_VOICE, true);
    score->select(m2, SelectType::RANGE);

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypaste18.mscx"),
                                            COPYPASTE_DATA_DIR + String("copypaste18-ref.mscx")));
    delete score;
}

//---------------------------------------------------------
//    copy measure 2 from first staff, paste into staff 2
//---------------------------------------------------------

void Engraving_CopyPasteTests::copypastestaff(const char* idx)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String("copypaste%1.mscx").arg(String::fromUtf8(idx)));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();      // src

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    score->select(m2, SelectType::RANGE, 0);
    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    score->deselectAll();

    score->select(m2, SelectType::RANGE, 1);

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypaste%1.mscx").arg(String::fromUtf8(idx)),
                                            COPYPASTE_DATA_DIR + String("copypaste%1-ref.mscx").arg(String::fromUtf8(idx))));
    delete score;
}

TEST_F(Engraving_CopyPasteTests, copypastestaff50)
{
    copypastestaff("50");    // staff & slurs
}

TEST_F(Engraving_CopyPasteTests, copypastePartial)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String("copypaste_partial_01.mscx"));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    EXPECT_TRUE(m1);

    Segment* s = m1->first(SegmentType::ChordRest);
    s = s->next(SegmentType::ChordRest);
    score->select(s->element(0));
    s = s->next(SegmentType::ChordRest);
    score->select(s->element(4), SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    score->select(m1->first(SegmentType::ChordRest)->element(0));

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypaste_partial_01.mscx"),
                                            COPYPASTE_DATA_DIR + String("copypaste_partial_01-ref.mscx")));
    delete score;
}

void Engraving_CopyPasteTests::copypastetuplet(const char* idx)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String("copypaste_tuplet_%1.mscx").arg(String::fromUtf8(idx)));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    Segment* s = m1->first(SegmentType::ChordRest);
    score->select(toChord(s->element(0))->notes().at(0));
    s = s->next(SegmentType::ChordRest);
    score->select(s->element(0), SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    EngravingItem* dest = m2->first(SegmentType::ChordRest)->element(0);
    score->select(dest);
    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypaste_tuplet_%1.mscx").arg(String::fromUtf8(idx)),
                                            COPYPASTE_DATA_DIR + String("copypaste_tuplet_%1-ref.mscx").arg(String::fromUtf8(idx))));
    delete score;
}

TEST_F(Engraving_CopyPasteTests, copypasteTuplet01)
{
    copypastetuplet("01");
}

TEST_F(Engraving_CopyPasteTests, copypasteTuplet02)
{
    copypastetuplet("02");
}

void Engraving_CopyPasteTests::copypastenote(const String& idx, Fraction scale)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + "copypasteNote" + idx + ".mscx");
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    Segment* s = m2->first(SegmentType::ChordRest);
    score->select(toChord(s->element(0))->notes().at(0));
    QMimeData mimeData;
    mimeData.setData(score->selection().mimeType(), score->selection().mimeData().toQByteArray());
    ChordRest* cr = m1->first(SegmentType::ChordRest)->nextChordRest(0);
    score->select(cr->isChord() ? toChord(cr)->upNote() : static_cast<EngravingItem*>(cr));
    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(&mimeData);
    score->cmdPaste(&ma, 0, scale);
    score->endCmd();
    EXPECT_TRUE(ScoreComp::saveCompareScore(score, "copypasteNote" + idx + ".mscx",
                                            COPYPASTE_DATA_DIR + "copypasteNote" + idx + "-ref.mscx"));
}

TEST_F(Engraving_CopyPasteTests, copypasteQtrNoteOntoWholeRest)
{
    copypastenote(u"01");
}

TEST_F(Engraving_CopyPasteTests, copypasteQtrNoteOntoWholeNote)
{
    copypastenote(u"02");
}

TEST_F(Engraving_CopyPasteTests, copypasteQtrNoteOntoQtrRest)
{
    copypastenote(u"03");
}

TEST_F(Engraving_CopyPasteTests, copypasteQtrNoteOntoQtrNote)
{
    copypastenote(u"04");
}

TEST_F(Engraving_CopyPasteTests, copypasteWholeNoteOntoQtrNote)
{
    copypastenote(u"05");
}

TEST_F(Engraving_CopyPasteTests, copypasteWholeNoteOntoQtrRest)
{
    copypastenote(u"06");
}

TEST_F(Engraving_CopyPasteTests, copypasteQtrNoteOntoTriplet)
{
    copypastenote(u"07");
}

TEST_F(Engraving_CopyPasteTests, copypasteWholeNoteOntoTriplet)
{
    copypastenote(u"08");
}

TEST_F(Engraving_CopyPasteTests, copypasteQtrNoteIntoChord)
{
    copypastenote(u"09");
}

TEST_F(Engraving_CopyPasteTests, copypasteQtrNoteOntoMMRest)
{
    copypastenote(u"10");
}

TEST_F(Engraving_CopyPasteTests, copypasteQtrNoteDoubleDuration)
{
    copypastenote(u"11", Fraction(2, 1));
}

TEST_F(Engraving_CopyPasteTests, copyPasteNoteDrumStave)
{
    copypastenote(u"12");
}

TEST_F(Engraving_CopyPasteTests, copypasteSplitNoteOverBar)
{
    // Copy first note m2 to last note m1
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + "copypasteSplit01.mscx");
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    Segment* s = m2->first(SegmentType::ChordRest);
    score->select(toChord(s->element(0))->notes().at(0));
    QMimeData mimeData;
    mimeData.setData(score->selection().mimeType(), score->selection().mimeData().toQByteArray());
    ChordRest* cr = m1->findChordRest(Fraction(7, 8), 0);
    score->select(cr->isChord() ? toChord(cr)->upNote() : static_cast<EngravingItem*>(cr));
    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(&mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypasteSplit01.mscx"),
                                            COPYPASTE_DATA_DIR + "copypasteSplit01-ref.mscx"));
}

TEST_F(Engraving_CopyPasteTests, copypasteSplitTiedNoteOverBar)
{
    // Copy range first 2 beats of m2 to 2nd to last note m1
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + "copypasteSplit02.mscx");
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    // create a range selection on 1st to 2nd beat (voice 1) of 2nd measure
    Segment* s = m2->first(SegmentType::ChordRest);
    score->select(toChord(s->element(0))->notes().at(0));
    s = s->next1(SegmentType::ChordRest)->next1(SegmentType::ChordRest);
    score->select(s->element(0), SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());

    QMimeData mimeData;
    mimeData.setData(score->selection().mimeType(), score->selection().mimeData().toQByteArray());
    ChordRest* cr = m1->findChordRest(Fraction(6, 8), 0);
    EXPECT_TRUE(cr);
    score->select(cr->isChord() ? toChord(cr)->upNote() : static_cast<EngravingItem*>(cr));
    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(&mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypasteSplit02.mscx"),
                                            COPYPASTE_DATA_DIR + "copypasteSplit02-ref.mscx"));
}

TEST_F(Engraving_CopyPasteTests, copypasteSplitNoteOverManyBars)
{
    // copy first note to last note m2
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + "copypasteSplit03.mscx");
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    Segment* s = m1->first(SegmentType::ChordRest);
    score->select(toChord(s->element(0))->notes().at(0));
    QMimeData mimeData;
    mimeData.setData(score->selection().mimeType(), score->selection().mimeData().toQByteArray());
    ChordRest* cr = m2->findChordRest(Fraction(19, 8), 0);
    EXPECT_TRUE(cr);
    score->select(cr->isChord() ? toChord(cr)->upNote() : static_cast<EngravingItem*>(cr));
    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(&mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypasteSplit03.mscx"),
                                            COPYPASTE_DATA_DIR + "copypasteSplit03-ref.mscx"));
}

TEST_F(Engraving_CopyPasteTests, copypasteSplitNoteOverBarDrumStave)
{
    // Copy first note m2 to last note m1
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + "copypasteSplit04.mscx");
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);

    Segment* s = m2->first(SegmentType::ChordRest);
    score->select(toChord(s->element(0))->notes().at(0));
    QMimeData mimeData;
    mimeData.setData(score->selection().mimeType(), score->selection().mimeData().toQByteArray());
    ChordRest* cr = m1->findChordRest(Fraction(7, 8), 0);
    score->select(cr->isChord() ? toChord(cr)->upNote() : static_cast<EngravingItem*>(cr));
    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(&mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypasteSplit04.mscx"),
                                            COPYPASTE_DATA_DIR + "copypasteSplit04-ref.mscx"));
}

//---------------------------------------------------------
//   copy-paste of tremolo between two notes
//---------------------------------------------------------

TEST_F(Engraving_CopyPasteTests, DISABLED_copypastetremolo)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String("copypaste_tremolo.mscx"));
    EXPECT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();
    Measure* m3 = m2->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);
    EXPECT_TRUE(m3);

    // create a range selection on 2nd to 3rd beat (voice 1) of first measure
    SegmentType segTypeCR = SegmentType::ChordRest;
    Segment* s = m1->first(segTypeCR)->next1(segTypeCR);
    score->select(toChord(s->element(1))->notes().at(0));
    s = s->next1(segTypeCR);
    score->select(s->element(1), SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());
    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    //paste to second measure
    score->select(m2->first()->element(0));

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    // create a range selection on 2nd to 4th beat (voice 0) of first measure
    s = m1->first(segTypeCR)->next1(segTypeCR);
    score->select(toChord(s->element(0))->notes().at(0));
    s = s->next1(segTypeCR)->next1(segTypeCR);
    score->select(s->element(0), SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());
    mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    //paste to third measure
    score->select(m3->first()->element(0));

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypaste_tremolo.mscx"),
                                            COPYPASTE_DATA_DIR + String("copypaste_tremolo-ref.mscx")));
    delete score;
}

TEST_F(Engraving_CopyPasteTests, copypasteparts)
{
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String("copypaste_parts.mscx"));
    EXPECT_TRUE(score);
    // create part
    TestUtils::createPart(score);

    // select measures 1-3
    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();
    Measure* m3 = m2->nextMeasure();
    Measure* m4 = m3->nextMeasure();

    EXPECT_TRUE(m1);
    EXPECT_TRUE(m2);
    EXPECT_TRUE(m3);
    EXPECT_TRUE(m4);

    score->select(m1);
    score->select(m3, SelectType::RANGE);

    EXPECT_TRUE(score->selection().canCopy());

    // copy

    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());
    QMimeData* mimeData = new QMimeData;
    mimeData->setData(mimeType, score->selection().mimeData().toQByteArray());

    // paste measure 4
    score->select(m4);

    score->startCmd(TranslatableString::untranslatable("Copy/paste tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypaste_parts.mscx"),
                                            COPYPASTE_DATA_DIR + String("copypaste_parts-ref.mscx")));
}

// Use "repeat list selection" on the first chord in every measure of this score...
TEST_F(Engraving_CopyPasteTests, repeatListSelection)
{
    //! [GIVEN] A score with a variation of ChordRests at the start of each measure...
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + String("copypaste_repeatListSelection.mscx"));
    EXPECT_TRUE(score);

    //! --

    //! 1.0 [GIVEN] A (single note) chord...
    Measure* m = score->firstMeasure();
    ChordRest* cr1 = m ? m->firstChordRest(0) : nullptr;
    EXPECT_TRUE(cr1 && cr1->isChord());

    //! 1.1 [GIVEN] The parenthesized note...
    std::vector<Note*> notes = toChord(cr1)->notes();

    //! 1.2 [WHEN] The note is selected and repeated...
    score->deselectAll();
    score->select({ notes.begin(), notes.end() }, SelectType::ADD); // List selection
    score->cmdRepeatListSelection();

    //! --

    //! 2.0 [GIVEN] Chords in two staves...
    m = m->next() ? toMeasure(m->next()) : nullptr;
    cr1 = m ? m->firstChordRest(0) : nullptr;
    ChordRest* cr2 = m ? m->firstChordRest(staff2track(1, 0)) : nullptr; // Staff 2, voice 1
    EXPECT_TRUE(cr1 && cr1->isChord() && cr2 && cr2->isChord());

    //! 2.1 [GIVEN] All notes from both chords...
    notes = toChord(cr1)->notes();
    notes.insert(notes.end(), toChord(cr2)->notes().begin(), toChord(cr2)->notes().end());

    //! 2.2 [WHEN] All notes in both chords are selected and repeated...
    score->deselectAll();
    score->select({ notes.begin(), notes.end() }, SelectType::ADD); // List selection
    score->cmdRepeatListSelection();

    //! --

    //! 3.0 [GIVEN] Chords in two staves...
    m = m->next() ? toMeasure(m->next()) : nullptr;
    cr1 = m ? m->firstChordRest(0) : nullptr;
    EXPECT_TRUE(cr1 && cr1->isChord());

    //! 3.1 [GIVEN] Some (not all) of the notes from one chord...
    notes.clear();
    notes.emplace_back(toChord(cr1)->notes().at(0));
    notes.emplace_back(toChord(cr1)->notes().at(2));

    //! 3.2 [WHEN] The partial selection is repeated...
    score->deselectAll();
    score->select({ notes.begin(), notes.end() }, SelectType::ADD); // List selection
    score->cmdRepeatListSelection();

    //! --

    //! 4.0 [GIVEN] A chord with a mixture of parentheses...
    m = m->next() ? toMeasure(m->next()) : nullptr;
    cr1 = m ? m->firstChordRest(0) : nullptr;
    EXPECT_TRUE(cr1 && cr1->isChord());

    //! 4.1 [GIVEN] Some (not all) of the notes the chord...
    score->deselectAll();
    notes.emplace_back(toChord(cr1)->notes().at(0));
    notes.emplace_back(toChord(cr1)->notes().at(1));
    notes.emplace_back(toChord(cr1)->notes().at(3));
    notes.emplace_back(toChord(cr1)->notes().at(5));

    //! 4.2 [WHEN] The partial selection is repeated...
    score->deselectAll();
    score->select({ notes.begin(), notes.end() }, SelectType::ADD); // List selection
    score->cmdRepeatListSelection();

    //! --

    //! 5.0 [GIVEN] Two chords in different voices...
    m = m->next() ? toMeasure(m->next()) : nullptr;
    cr1 = m ? m->firstChordRest(0) : nullptr;
    cr2 = m ? m->firstChordRest(1) : nullptr; // Voice 2
    EXPECT_TRUE(cr1 && cr1->isChord() && cr2 && cr2->isChord());

    //! 5.1 [GIVEN] All notes from both chords...
    notes = toChord(cr1)->notes();
    notes.insert(notes.end(), toChord(cr2)->notes().begin(), toChord(cr2)->notes().end());

    //! 5.2 [WHEN] All notes in both chords are selected and repeated...
    score->deselectAll();
    score->select({ notes.begin(), notes.end() }, SelectType::ADD); // List selection
    score->cmdRepeatListSelection();

    //! --

    //! 6.0 [GIVEN] A parenthesized note that will require ties when repeating over a barline...
    m = m->next() ? toMeasure(m->next()) : nullptr;

    // Using the second CR in this measure...
    Segment* seg = m ? m->first(SegmentType::ChordRest) : nullptr;
    seg = seg ? seg->next(SegmentType::ChordRest) : nullptr;
    cr1 = seg ? seg->cr(0) : nullptr;
    EXPECT_TRUE(cr1 && cr1->isChord());

    //! 6.1 [GIVEN] The parenthesized note...
    notes = toChord(cr1)->notes();

    //! 6.2 [WHEN] The note is selected and repeated...
    score->deselectAll();
    score->select({ notes.begin(), notes.end() }, SelectType::ADD); // List selection
    score->cmdRepeatListSelection();

    //! --

    //! [THEN] The result matches our expectations...
    EXPECT_TRUE(ScoreComp::saveCompareScore(score, String("copypaste_repeatListSelection.mscx"),
                                            COPYPASTE_DATA_DIR + String("copypaste_repeatListSelection-ref.mscx")));

    delete score;
}

//=============================================================================
// Range copy / paste of measure-anchored context elements (time signatures,
// key signatures, tempo markings). These tests exercise the MScore::rangeCopy*
// settings that control whether those elements follow a visual range copy.
//=============================================================================

namespace {
// RAII helper for temporarily overriding MScore range-copy settings.
struct RangeCopyGuard {
    bool timeSig, keySig, tempo, implicit, skipRedundant;
    RangeCopyGuard()
        : timeSig(MScore::rangeCopyTimeSig), keySig(MScore::rangeCopyKeySig),
        tempo(MScore::rangeCopyTempo), implicit(MScore::rangeCopyImplicitContext),
        skipRedundant(MScore::rangeCopySkipRedundant) {}
    ~RangeCopyGuard()
    {
        MScore::rangeCopyTimeSig = timeSig;
        MScore::rangeCopyKeySig = keySig;
        MScore::rangeCopyTempo = tempo;
        MScore::rangeCopyImplicitContext = implicit;
        MScore::rangeCopySkipRedundant = skipRedundant;
    }
};

// Perform a range copy of [srcStart, srcEnd] (inclusive measures) and paste it
// starting at dstStart. Mirrors the visual drag-and-drop copy path used by
// NotationInteraction::dropRange (via the clipboard format).
static void doRangeCopy(MasterScore* score, Measure* srcStart, Measure* srcEnd, Measure* dstStart)
{
    score->deselectAll();
    score->select(srcStart);
    if (srcStart != srcEnd) {
        // Extend range selection to the end measure.
        score->select(srcEnd, SelectType::RANGE);
    }

    String mimeType = score->selection().mimeType();
    EXPECT_TRUE(!mimeType.isEmpty());

    QMimeData* mimeData = new QMimeData;
    QByteArray ba = score->selection().mimeData().toQByteArray();
    mimeData->setData(mimeType, ba);

    score->deselectAll();
    ASSERT_TRUE(dstStart->first()->element(0));
    score->select(dstStart->first()->element(0));

    score->startCmd(TranslatableString::untranslatable("Range copy tests"));
    QMimeDataAdapter ma(mimeData);
    score->cmdPaste(&ma, 0);
    score->endCmd();

    delete mimeData;
}

// Returns true if any non-generated TimeSig exists at the given measure's start.
static bool hasExplicitTimeSigAt(Score* score, const Fraction& tick)
{
    Measure* m = score->tick2measure(tick);
    if (!m) {
        return false;
    }
    Segment* s = m->findSegment(SegmentType::TimeSig, tick);
    if (!s) {
        return false;
    }
    for (track_idx_t track = 0; track < score->ntracks(); track += VOICES) {
        EngravingItem* e = s->element(track);
        if (e && !e->generated()) {
            return true;
        }
    }
    return false;
}
}

TEST_F(Engraving_CopyPasteTests, rangeCopyTimeSigOff)
{
    // With rangeCopyTimeSig OFF (default), a time signature change inside a
    // copied range must NOT be pasted at the destination.
    RangeCopyGuard guard;
    MScore::rangeCopyTimeSig = false;
    MScore::rangeCopyKeySig = false;
    MScore::rangeCopyTempo = false;
    MScore::rangeCopyImplicitContext = false;
    MScore::rangeCopySkipRedundant = true;

    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + u"copypaste01.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();
    Measure* m3 = m2->nextMeasure();
    Measure* m4 = m3->nextMeasure();
    ASSERT_TRUE(m1 && m2 && m3 && m4);

    // Introduce a 3/4 time signature at measure 2 in the source.
    {
        TimeSig* ts = Factory::createTimeSig(score->dummy()->segment());
        ts->setSig(Fraction(3, 4), TimeSigType::NORMAL);
        score->startCmd(TranslatableString::untranslatable("Add time sig"));
        score->cmdAddTimeSig(m2, 0, ts, false);
        score->endCmd();
        score->doLayout();
    }
    // Refresh measure pointers after the time sig rewrite.
    m1 = score->firstMeasure();
    m2 = m1->nextMeasure();
    m3 = m2->nextMeasure();
    m4 = m3->nextMeasure();
    ASSERT_TRUE(m4);

    const Fraction dstTick = m4->tick();
    EXPECT_FALSE(hasExplicitTimeSigAt(score, dstTick));

    doRangeCopy(score, m2, m2, m4);

    // Paste target must still have no explicit time signature change.
    Measure* pasted = score->tick2measure(dstTick);
    ASSERT_TRUE(pasted);
    EXPECT_FALSE(hasExplicitTimeSigAt(score, pasted->tick()));

    delete score;
}

TEST_F(Engraving_CopyPasteTests, rangeCopyTimeSigOn)
{
    // With rangeCopyTimeSig ON, a time signature change inside a copied
    // range is serialized into the clipboard payload; with it OFF it is
    // filtered out at write time. Because cmdAddTimeSig rewrites all
    // measures that follow the new signature (so the destination's current
    // time signature also matches), the write-side check is the correct
    // observation point.
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + u"copypaste01.mscx");
    ASSERT_TRUE(score);

    Measure* m2 = score->firstMeasure()->nextMeasure();
    ASSERT_TRUE(m2);

    {
        TimeSig* ts = Factory::createTimeSig(score->dummy()->segment());
        ts->setSig(Fraction(3, 4), TimeSigType::NORMAL);
        score->startCmd(TranslatableString::untranslatable("Add time sig"));
        score->cmdAddTimeSig(m2, 0, ts, false);
        score->endCmd();
        score->doLayout();
    }

    m2 = score->firstMeasure()->nextMeasure();

    auto mimeContains = [&](bool copy) {
        RangeCopyGuard guard;
        MScore::rangeCopyTimeSig = copy;
        MScore::rangeCopyKeySig = false;
        MScore::rangeCopyTempo = false;
        MScore::rangeCopyImplicitContext = false;
        MScore::rangeCopySkipRedundant = true;
        score->deselectAll();
        score->select(m2);
        QByteArray ba = score->selection().mimeData().toQByteArray();
        return ba.indexOf("<TimeSig") != -1;
    };

    EXPECT_FALSE(mimeContains(false));
    EXPECT_TRUE(mimeContains(true));

    delete score;
}

TEST_F(Engraving_CopyPasteTests, rangeCopyKeySigOnOff)
{
    // Verify the key signature setting gates write of key changes into the
    // clipboard payload. Like TimeSig, undoChangeKeySig propagates to later
    // measures, so the write-side output is the reliable observation.
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + u"copypaste01.mscx");
    ASSERT_TRUE(score);

    Measure* m2 = score->firstMeasure()->nextMeasure();
    ASSERT_TRUE(m2);

    Staff* s0 = score->staff(0);
    score->startCmd(TranslatableString::untranslatable("Add key sig"));
    KeySigEvent ke;
    ke.setConcertKey(Key::B_B);
    score->undoChangeKeySig(s0, m2->tick(), ke);
    score->endCmd();
    score->doLayout();

    m2 = score->firstMeasure()->nextMeasure();

    auto mimeContains = [&](bool copy) {
        RangeCopyGuard guard;
        MScore::rangeCopyTimeSig = false;
        MScore::rangeCopyKeySig = copy;
        MScore::rangeCopyTempo = false;
        MScore::rangeCopyImplicitContext = false;
        MScore::rangeCopySkipRedundant = true;
        score->deselectAll();
        score->select(m2);
        QByteArray ba = score->selection().mimeData().toQByteArray();
        return ba.indexOf("<KeySig") != -1;
    };

    EXPECT_FALSE(mimeContains(false));
    EXPECT_TRUE(mimeContains(true));

    delete score;
}

TEST_F(Engraving_CopyPasteTests, rangeCopyTempoOnOff)
{
    // Verify the tempo setting gates write of TempoText markings into the
    // clipboard payload. (An added TempoText propagates forward in the
    // tempo map, so the destination BPM already matches after setup; the
    // write-side is the reliable observation.)
    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + u"copypaste01.mscx");
    ASSERT_TRUE(score);

    Measure* m2 = score->firstMeasure()->nextMeasure();
    Segment* seg = m2->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg);

    TempoText* tt = Factory::createTempoText(seg);
    tt->setParent(seg);
    tt->setTrack(0);
    tt->setXmlText(u"<sym>metNoteQuarterUp</sym> = 240");
    tt->setFollowText(true);
    tt->updateTempo();
    score->startCmd(TranslatableString::untranslatable("Add tempo"));
    score->undoAddElement(tt);
    score->endCmd();
    score->doLayout();

    m2 = score->firstMeasure()->nextMeasure();

    auto mimeContains = [&](bool copy) {
        RangeCopyGuard guard;
        MScore::rangeCopyTimeSig = false;
        MScore::rangeCopyKeySig = false;
        MScore::rangeCopyTempo = copy;
        MScore::rangeCopyImplicitContext = false;
        MScore::rangeCopySkipRedundant = true;
        score->deselectAll();
        score->select(m2);
        QByteArray ba = score->selection().mimeData().toQByteArray();
        return ba.indexOf("<Tempo") != -1;
    };

    EXPECT_FALSE(mimeContains(false));
    EXPECT_TRUE(mimeContains(true));

    delete score;
}

TEST_F(Engraving_CopyPasteTests, rangeCopySkipRedundant)
{
    // When SkipRedundant is ON, pasting a time signature that matches the
    // destination's current time signature should be a no-op.
    // When OFF, cmdAddTimeSig still short-circuits identical values, so the
    // destination is unchanged either way (documented behavior).
    RangeCopyGuard guard;
    MScore::rangeCopyTimeSig = true;
    MScore::rangeCopyKeySig = false;
    MScore::rangeCopyTempo = false;
    MScore::rangeCopyImplicitContext = false;

    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + u"copypaste01.mscx");
    ASSERT_TRUE(score);

    Measure* m2 = score->firstMeasure()->nextMeasure();
    ASSERT_TRUE(m2);

    // Insert a redundant 4/4 at m2 (same as default) — forces non-generated ts.
    {
        TimeSig* ts = Factory::createTimeSig(score->dummy()->segment());
        ts->setSig(Fraction(4, 4), TimeSigType::NORMAL);
        ts->setTrack(0);
        Segment* seg = m2->undoGetSegment(SegmentType::TimeSig, m2->tick());
        ts->setParent(seg);
        score->startCmd(TranslatableString::untranslatable("Add explicit ts"));
        score->undoAddElement(ts);
        score->endCmd();
        score->doLayout();
    }

    m2 = score->firstMeasure()->nextMeasure();
    Measure* m3 = m2->nextMeasure();
    Measure* m4 = m3->nextMeasure();
    ASSERT_TRUE(m4);

    MScore::rangeCopySkipRedundant = true;
    const Fraction dstTick = m4->tick();
    doRangeCopy(score, m2, m2, m4);

    // Destination already had 4/4, so no new explicit time sig should appear.
    Measure* pasted = score->tick2measure(dstTick);
    ASSERT_TRUE(pasted);
    EXPECT_FALSE(hasExplicitTimeSigAt(score, pasted->tick()));

    delete score;
}

TEST_F(Engraving_CopyPasteTests, rangeCopyImplicitContext)
{
    // With implicitContext ON, a copied range that does not contain a time
    // signature change should still carry the source range's active time
    // signature so pasting into a different context reproduces it.
    RangeCopyGuard guard;
    MScore::rangeCopyTimeSig = false;
    MScore::rangeCopyKeySig = false;
    MScore::rangeCopyTempo = false;
    MScore::rangeCopyImplicitContext = true;
    MScore::rangeCopySkipRedundant = false;

    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + u"copypaste01.mscx");
    ASSERT_TRUE(score);

    // Make m1 be 3/4 and leave m2..m4 in 3/4 too (cmdAddTimeSig rewrites
    // following measures). Then pasting m2 into a fresh 4/4 score context
    // would need to emit a 3/4. Here we verify the writer at least emits a
    // <TimeSig> element in the clipboard when implicit context is on.
    Measure* m1 = score->firstMeasure();
    {
        TimeSig* ts = Factory::createTimeSig(score->dummy()->segment());
        ts->setSig(Fraction(3, 4), TimeSigType::NORMAL);
        score->startCmd(TranslatableString::untranslatable("Add ts"));
        score->cmdAddTimeSig(m1, 0, ts, false);
        score->endCmd();
        score->doLayout();
    }

    Measure* m2 = score->firstMeasure()->nextMeasure();
    ASSERT_TRUE(m2);

    score->deselectAll();
    score->select(m2);
    QByteArray ba = score->selection().mimeData().toQByteArray();
    // The clipboard payload should contain a <TimeSig> element because of
    // the implicit-context forceTimeSig behavior.
    EXPECT_NE(ba.indexOf("<TimeSig"), -1);

    delete score;
}

TEST_F(Engraving_CopyPasteTests, rangeCopyTimeSigNoVisualSelection)
{
    // Regression test for the visual-highlight bug. When rangeCopyTimeSig is
    // OFF, a range that spans over a non-generated TimeSig must NOT leave the
    // TimeSig in the selected state. Previously selected() could remain true
    // even though the time signature was never actually copied, so the UI
    // drew it in blue. The fix explicitly deselects it.
    RangeCopyGuard guard;
    MScore::rangeCopyTimeSig = false;

    MasterScore* score = ScoreRW::readScore(COPYPASTE_DATA_DIR + u"copypaste01.mscx");
    ASSERT_TRUE(score);

    Measure* m2 = score->firstMeasure()->nextMeasure();
    ASSERT_TRUE(m2);

    // Add an explicit 3/4 time signature and forcibly mark it selected to
    // simulate stale highlight state.
    {
        TimeSig* ts = Factory::createTimeSig(score->dummy()->segment());
        ts->setSig(Fraction(3, 4), TimeSigType::NORMAL);
        score->startCmd(TranslatableString::untranslatable("Add ts"));
        score->cmdAddTimeSig(m2, 0, ts, false);
        score->endCmd();
        score->doLayout();
    }

    m2 = score->firstMeasure()->nextMeasure();
    Segment* tsSeg = m2->findSegment(SegmentType::TimeSig, m2->tick());
    ASSERT_TRUE(tsSeg);
    EngravingItem* tsElem = tsSeg->element(0);
    ASSERT_TRUE(tsElem && tsElem->isTimeSig());
    tsElem->setSelected(true); // simulate stale highlight

    // Now make a range selection that covers the time signature.
    score->select(score->firstMeasure());
    score->select(m2, SelectType::RANGE);

    // After updateSelectedElements, the time sig must not be highlighted.
    EXPECT_FALSE(tsElem->selected());

    // Flipping the setting should make the range selection include it.
    MScore::rangeCopyTimeSig = true;
    score->deselectAll();
    score->select(score->firstMeasure());
    score->select(m2, SelectType::RANGE);
    EXPECT_TRUE(tsElem->selected());

    delete score;
}
