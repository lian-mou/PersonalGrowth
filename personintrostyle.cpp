#include "personintropage_p.h"

// 个人说明书模块的集中样式表。
// 选择器使用稳定 objectName，对应页面语义而不是临时控件层级，
// 因此页面拆分类后仍能保持一致视觉效果。
void PersonIntroPage::setPageStyle()
{
    // 一次设置到聚合页根节点，所有子页面通过 Qt 样式继承获得规则。
    setStyleSheet(R"(
        /* 页面画布与基础文字 */
        #PersonIntroPage, #IntroCanvas, #IntroScrollArea, #IntroContentStack {
            background: #F3F7F3;
            border: none;
        }

        QLabel {
            color: #46564D;
            font-size: 13px;
        }

        #PageTitle {
            color: #24352B;
            font-size: 20px;
            font-weight: 600;
        }

        /* 页头、完成状态与页签导航 */
        #PageHeader {
            background: #FBFCFB;
            border: 1px solid #D4E2D7;
            border-radius: 10px;
        }

        #PageSubtitle, #SectionMeta {
            color: #66766D;
            font-size: 12px;
        }

        #HeaderPurpose {
            background: #FFFFFF;
            border: 1px solid #D8E6DA;
            border-radius: 8px;
        }

        #HeaderPurposeTitle {
            color: #315A42;
            font-size: 12px;
            font-weight: 600;
        }

        #HeaderPurposeMeta, #HeaderUpdated, #HeaderStatusLabel {
            color: #66766D;
            font-size: 11px;
        }

        #HeaderCompletion {
            color: #2D5A3D;
            font-size: 14px;
            font-weight: 600;
        }

        #SaveStatus, #InlineStatus {
            color: #5A7563;
            font-size: 11px;
        }

        #SaveStatus[error="true"], #InlineStatus[error="true"] {
            color: #A14F4F;
        }

        #TabBar {
            background: #DCE7DE;
            border: none;
            border-radius: 8px;
        }

        #TabButton {
            min-height: 42px;
            padding: 0 12px;
            color: #405148;
            background: #FBFCFA;
            border: none;
            border-radius: 0;
            font-size: 13px;
            font-weight: 500;
        }

        #TabButton[tabPosition="first"] {
            border-top-left-radius: 8px;
            border-bottom-left-radius: 8px;
        }

        #TabButton[tabPosition="last"] {
            border-top-right-radius: 8px;
            border-bottom-right-radius: 8px;
        }

        #TabButton:hover {
            color: #2D5A3D;
            background: #EEF5EF;
        }

        #TabButton:checked {
            color: #FFFFFF;
            background: #477F67;
            font-weight: 600;
        }

        /* 总览页主要卡片和侧栏卡片 */
        #HeroCard, #ContentCard, #SideCard, #ActionCard, #TopicHeader, #TopicCard {
            background: #FFFFFF;
            border: 1px solid #D7E4DA;
            border-radius: 10px;
        }

        /* 人生故事：摘要、时间线和编辑表单 */
        #StoryHeader, #StoryTimelineCard, #StoryEditorCard {
            background: #FFFFFF;
            border: 1px solid #D7E4DA;
            border-radius: 10px;
        }

        #StoryHeader {
            background: #F8FBF8;
            border-color: #BCD7C1;
        }

        #StoryTitle {
            color: #24352B;
            font-size: 18px;
            font-weight: 600;
        }

        #StoryStats {
            background: #DCE7DE;
            border: none;
            border-radius: 9px;
        }

        #StoryStatItem {
            background: #FFFFFF;
            border: none;
        }

        #StoryStatValue {
            color: #2D5A3D;
            font-size: 18px;
            font-weight: 600;
        }

        #StoryStatName {
            color: #66766D;
            font-size: 11px;
        }

        #StoryEventRow {
            background: #FAFCFA;
            border: 1px solid #DFEAE1;
            border-radius: 8px;
        }

        #StoryEventRow:hover {
            background: #F3F8F3;
            border-color: #BED7C3;
        }

        #StoryEventRow[selected="true"] {
            background: #EDF5EE;
            border: 1px solid #8DB79A;
        }

        #StoryYear {
            color: #315A42;
            font-size: 12px;
            font-weight: 600;
        }

        #StoryDate {
            color: #66766D;
            font-size: 11px;
        }

        #StoryEventTitle {
            color: #2F4437;
            font-size: 13px;
            font-weight: 600;
        }

        #StoryTypeTag {
            color: #3D7052;
            background: #E8F5E9;
            border-radius: 7px;
            padding: 2px 7px;
            font-size: 11px;
            font-weight: 500;
        }

        #StoryExcerpt {
            color: #52645A;
            font-size: 12px;
        }

        #StoryLearning {
            color: #3D7052;
            font-size: 11px;
        }

        #StoryOpenButton {
            min-height: 26px;
            color: #315A42;
            background: transparent;
            border: none;
            padding: 4px 7px;
            font-size: 12px;
        }

        #StoryOpenButton:hover {
            background: #E4F0E6;
        }

        #StoryEmpty {
            background: #F8FBF8;
            border: 1px dashed #C5D9C9;
            border-radius: 8px;
        }

        #FieldLabel {
            color: #405148;
            font-size: 12px;
            font-weight: 500;
        }

        #StoryDateEdit, #StoryLineEdit, #StoryTypeCombo, #StoryTextEdit {
            color: #405148;
            background: #FAFCFA;
            border: 1px solid #D4E3D6;
            border-radius: 7px;
            padding: 7px 9px;
            selection-background-color: #A8D5BA;
            font-size: 12px;
        }

        #StoryDateEdit, #StoryLineEdit, #StoryTypeCombo {
            min-height: 20px;
        }

        #StoryDateEdit:focus, #StoryLineEdit:focus,
        #StoryTypeCombo:focus, #StoryTextEdit:focus {
            background: #FFFFFF;
            border-color: #4A7C63;
        }

        #StoryTypeCombo::drop-down {
            border: none;
            width: 24px;
        }

        #DangerTextButton {
            color: #9A5151;
            background: transparent;
            border: none;
            padding: 6px 2px;
        }

        #DangerTextButton:hover {
            color: #7C3838;
            text-decoration: underline;
        }

        /* 价值观：标签库、优先级、证据和冲突记录 */
        #ValuesHeader, #ValuesCard, #ValuesDeclaration {
            background: #FFFFFF;
            border: 1px solid #D7E4DA;
            border-radius: 10px;
        }

        #ValuesHeader {
            background: #F8FBF8;
            border-color: #BCD7C1;
        }

        #ValuesTitle {
            color: #24352B;
            font-size: 18px;
            font-weight: 600;
        }

        #ValuesStats {
            background: #DCE7DE;
            border: none;
            border-radius: 9px;
        }

        #ValuesStatItem {
            background: #FFFFFF;
            border: none;
        }

        #ValuesStatValue {
            color: #2D5A3D;
            font-size: 18px;
            font-weight: 600;
        }

        #ValuesStatName {
            color: #66766D;
            font-size: 11px;
        }

        #ValueChip {
            min-height: 34px;
            color: #52645A;
            background: #F8FBF8;
            border: 1px solid #D7E4DA;
            border-radius: 8px;
            padding: 5px 8px;
            font-size: 11px;
            font-weight: 500;
        }

        #ValueChip:hover {
            color: #315A42;
            background: #EEF5EF;
            border-color: #AACBB2;
        }

        #ValueChip:checked {
            color: #FFFFFF;
            background: #4A7C63;
            border-color: #4A7C63;
            font-weight: 600;
        }

        #ValueDragHint {
            color: #718078;
            background: transparent;
            border-radius: 6px;
            padding: 4px 7px;
            font-size: 10px;
        }

        #ValueDragHint[dragActive="true"] {
            color: #2D5A3D;
            background: #E8F5E9;
            font-weight: 600;
        }

        #ValuePriorityList {
            color: #2F4437;
            background: transparent;
            border: none;
            outline: none;
            font-size: 12px;
            font-weight: 600;
        }

        #ValuePriorityList::item {
            color: #2F4437;
            background: #FAFCFA;
            border: 1px solid #DFEAE1;
            border-radius: 8px;
            padding: 8px 10px;
        }

        #ValuePriorityList::item:hover {
            background: #F1F7F2;
            border-color: #B9D4BE;
        }

        #ValuePriorityList::item:selected {
            color: #244F35;
            background: #E8F3EA;
            border: 2px solid #4A7C63;
            padding-left: 9px;
        }

        #ValuePriorityList:focus {
            border: 1px solid #4A7C63;
            border-radius: 8px;
        }

        #ValuesEmpty {
            color: #718078;
            background: #F8FBF8;
            border: 1px dashed #C8DCCB;
            border-radius: 8px;
            padding: 18px;
            font-size: 10px;
        }

        #ValuesCustomEdit, #ValuesEvidenceCombo, #ValuesEvidenceEdit,
        #ValuesConflictFirstCombo, #ValuesConflictSecondCombo,
        #ValuesConflictScenarioEdit, #ValuesConflictDecisionEdit,
        #ValuesDeclarationEdit {
            color: #405148;
            background: #FAFCFA;
            border: 1px solid #D4E3D6;
            border-radius: 7px;
            padding: 7px 9px;
            selection-background-color: #A8D5BA;
            font-size: 10px;
        }

        #ValuesCustomEdit, #ValuesEvidenceCombo, #ValuesEvidenceEdit,
        #ValuesConflictFirstCombo, #ValuesConflictSecondCombo,
        #ValuesConflictScenarioEdit, #ValuesConflictDecisionEdit {
            min-height: 20px;
        }

        #ValuesCustomEdit:focus, #ValuesEvidenceCombo:focus, #ValuesEvidenceEdit:focus,
        #ValuesConflictFirstCombo:focus, #ValuesConflictSecondCombo:focus,
        #ValuesConflictScenarioEdit:focus, #ValuesConflictDecisionEdit:focus,
        #ValuesDeclarationEdit:focus {
            background: #FFFFFF;
            border-color: #4A7C63;
        }

        #ValuesEvidenceCombo::drop-down, #ValuesConflictFirstCombo::drop-down,
        #ValuesConflictSecondCombo::drop-down {
            border: none;
            width: 24px;
        }

        #ValueEvidenceRow, #ValueConflictRow {
            background: #F8FBF8;
            border: 1px solid #E0EBE2;
            border-radius: 7px;
        }

        #ValueEvidenceName, #ValueConflictTitle {
            color: #315A42;
            font-size: 10px;
            font-weight: 600;
        }

        #ValueEvidenceText, #ValueConflictText {
            color: #5A6B61;
            font-size: 9px;
        }

        #ValuesDeclaration {
            background: #F4F8F4;
            border-color: #C5DCC9;
        }

        #ValuesSummary {
            color: #405148;
            font-size: 11px;
        }

        /* 健康状态：评分、恢复行动、底线和历史节律 */
        #HealthHero, #HealthCard, #HealthManualCard {
            background: #FFFFFF;
            border: 1px solid #D7E4DA;
            border-radius: 10px;
        }

        #HealthHero {
            background: #F8FBF8;
            border-color: #B8D4BE;
        }

        #HealthTitle {
            color: #24352B;
            font-size: 18px;
            font-weight: 600;
        }

        #HealthScoreBlock {
            background: #EDF5EE;
            border: none;
            border-radius: 10px;
        }

        #HealthScore {
            color: #315F43;
            font-size: 24px;
            font-weight: 600;
            background: transparent;
        }

        #HealthScore[level="watch"] {
            color: #7A5B1E;
            background: transparent;
        }

        #HealthScore[level="low"] {
            color: #9A5151;
            background: transparent;
        }

        #HealthScoreDivider {
            background: #C8DCCB;
            border: none;
        }

        #HealthState {
            color: #2F4437;
            font-size: 14px;
            font-weight: 600;
            padding: 0;
        }

        #HealthGuidance, #HealthHelper, #HealthRhythmMeta {
            color: #66766D;
            font-size: 11px;
        }

        #HealthGuidance {
            padding: 0;
            color: #5F7267;
            font-size: 12px;
        }

        #HealthMetricRow {
            min-height: 31px;
            background: transparent;
        }

        #HealthMetricName {
            color: #405148;
            font-size: 12px;
            font-weight: 500;
        }

        #HealthMetricValue {
            color: #2D5A3D;
            background: #EDF5EE;
            border-radius: 7px;
            padding: 4px 0;
            font-size: 12px;
            font-weight: 600;
        }

        #HealthSlider {
            min-height: 28px;
            max-height: 28px;
            background: transparent;
            border: none;
        }

        #HealthRecoveryButton {
            min-height: 34px;
            color: #46564D;
            background: #F8FBF8;
            border: 1px solid #D9E6DB;
            border-radius: 8px;
            padding: 4px 10px;
            text-align: left;
            font-size: 11px;
            font-weight: 500;
        }

        #HealthRecoveryButton:hover {
            color: #315A42;
            background: #EEF5EF;
            border-color: #AFCDB5;
        }

        #HealthRecoveryButton:checked {
            color: #FFFFFF;
            background: #4A7C63;
            border-color: #4A7C63;
        }

        #HealthRhythmDate, #HealthRhythmValue {
            color: #66766D;
            font-size: 10px;
        }

        #HealthRhythmBar {
            min-height: 7px;
            max-height: 7px;
            background: #E3ECE5;
            border: none;
            border-radius: 3px;
        }

        #HealthRhythmBar::chunk {
            background: #679477;
            border-radius: 3px;
        }

        #HealthRhythmBar[empty="true"]::chunk {
            background: #DCE7DE;
        }

        #HealthBaselineCheck {
            min-height: 28px;
            spacing: 8px;
            color: #46564D;
            font-size: 12px;
        }

        #HealthBaselineCheck::indicator {
            width: 17px;
            height: 17px;
            background: #FFFFFF;
            border: 1px solid #BFD2C3;
            border-radius: 5px;
        }

        #HealthBaselineCheck::indicator:hover {
            border-color: #4A7C63;
        }

        #HealthBaselineCheck::indicator:checked {
            background: #4A7C63;
            border-color: #4A7C63;
        }

        #HealthManualField {
            background: #F8FBF8;
            border: none;
            border-radius: 8px;
        }

        #HealthManualTitle {
            color: #315A42;
            font-size: 11px;
            font-weight: 600;
        }

        #HealthManualEdit {
            color: #405148;
            background: #FFFFFF;
            border: 1px solid #D5E3D7;
            border-radius: 7px;
            padding: 7px 8px;
            selection-background-color: #A8D5BA;
            font-size: 11px;
        }

        #HealthManualEdit:focus {
            border-color: #4A7C63;
        }

        #HeroCard {
            background: #FBFCFB;
            border-color: #BCD7C1;
        }

        #ActionCard {
            background: #FBFCFB;
        }

        #PageTitle, #SectionTitle, #CardTitle, #TopicTitle {
            color: #24352B;
        }

        #SectionTitle {
            font-size: 16px;
            font-weight: 600;
        }

        #CardTitle, #TopicTitle {
            font-size: 15px;
            font-weight: 600;
        }

        #BodyText {
            color: #46564D;
            font-size: 13px;
        }

        #MoodButton {
            min-height: 34px;
            color: #52645A;
            background: #FFFFFF;
            border: 1px solid #D4E3D6;
            border-radius: 8px;
            font-size: 12px;
            font-weight: 500;
        }

        #MoodButton:hover {
            color: #315A42;
            background: #EEF5EF;
        }

        #MoodButton:checked {
            color: #FFFFFF;
            background: #4A7C63;
            border-color: #4A7C63;
            font-weight: 600;
        }

        #FocusEdit, #EvidenceEdit, #ActionEdit, #ProfileEditor {
            color: #405148;
            background: #FAFCFA;
            border: 1px solid #D4E3D6;
            border-radius: 8px;
            padding: 8px 10px;
            selection-background-color: #A8D5BA;
            font-size: 13px;
        }

        #FocusEdit, #EvidenceEdit, #ActionEdit {
            min-height: 20px;
        }

        #FocusEdit:focus, #EvidenceEdit:focus, #ActionEdit:focus, #ProfileEditor:focus {
            background: #FFFFFF;
            border-color: #4A7C63;
        }

        #ProfileEditor[readOnly="true"] {
            color: #4E6055;
            background: transparent;
            border-color: transparent;
            padding: 4px 0;
        }

        #TopicPrompt {
            color: #66766D;
            font-size: 11px;
        }

        #CompletionValue {
            color: #2D5A3D;
            font-size: 15px;
            font-weight: 600;
        }

        QProgressBar {
            background: #E4ECE6;
            border: none;
            border-radius: 3px;
        }

        QProgressBar::chunk {
            background: #4A7C63;
            border-radius: 3px;
        }

        #JumpButton {
            min-height: 28px;
            color: #405148;
            background: transparent;
            border: none;
            border-bottom: 1px solid #E4ECE6;
            border-radius: 0;
            padding: 6px 2px;
            text-align: left;
            font-size: 12px;
            font-weight: 500;
        }

        #JumpButton:hover {
            color: #2D5A3D;
            background: #F2F7F3;
        }

        #EvidenceRow {
            background: #F7FAF7;
            border: 1px solid #E0EBE2;
            border-radius: 7px;
        }

        #EvidenceDate {
            color: #66766D;
            font-size: 11px;
        }

        #EvidenceText {
            color: #405148;
            font-size: 12px;
        }

        #ActionText {
            color: #304C3A;
            background: #EAF3EB;
            border-radius: 8px;
            padding: 10px;
            font-size: 13px;
            font-weight: 500;
        }

        #AiInsightHero, #AiInsightSourcePanel, #AiInsightReport {
            background: #FFFFFF;
            border: 1px solid #D7E4DA;
            border-radius: 10px;
        }

        #AiInsightHero {
            background: #F8FBF8;
            border-color: #B8D4BE;
        }

        #AiInsightTitle {
            color: #24352B;
            font-size: 18px;
            font-weight: 600;
        }

        #AiInsightSubtitle, #AiInsightStatus {
            color: #66766D;
            font-size: 12px;
        }

        #AiInsightStatus {
            background: #EEF6F0;
            border: 1px solid #D7E4DA;
            border-radius: 8px;
            padding: 8px 10px;
        }

        #AiInsightCheck {
            min-height: 30px;
            spacing: 8px;
            color: #46564D;
            font-size: 12px;
            font-weight: 500;
        }

        #AiInsightCheck::indicator {
            width: 17px;
            height: 17px;
            background: #FFFFFF;
            border: 1px solid #BFD2C3;
            border-radius: 5px;
        }

        #AiInsightCheck::indicator:hover {
            border-color: #4A7C63;
        }

        #AiInsightCheck::indicator:checked {
            background: #4A7C63;
            border-color: #4A7C63;
        }

        #AiInsightTheme {
            color: #304C3A;
            background: #F4F8F4;
            border: 1px solid #D7E4DA;
            border-radius: 8px;
            padding: 12px;
            font-size: 13px;
            line-height: 1.5;
        }

        #AiInsightCard, #AiInsightQuestionPanel {
            background: #F8FBF8;
            border: 1px solid #E0EBE2;
            border-radius: 9px;
        }

        #AiInsightQuestionRow {
            background: #FFFFFF;
            border: 1px solid #E0EBE2;
            border-radius: 7px;
        }

        #AiInsightCardTitle {
            color: #315A42;
            font-size: 12px;
            font-weight: 600;
        }

        #AiInsightBody {
            color: #405148;
            font-size: 12px;
        }

        QPushButton {
            min-height: 20px;
            padding: 7px 12px;
            border-radius: 8px;
            font-size: 13px;
            font-weight: 500;
        }

        #PrimaryButton, #ValuesEvidenceButton, #ValuesDeclarationButton {
            color: #FFFFFF;
            background: #4A7C63;
            border: 1px solid #4A7C63;
        }

        #PrimaryButton:hover, #ValuesEvidenceButton:hover, #ValuesDeclarationButton:hover {
            background: #3A7050;
            border-color: #3A7050;
        }

        #PrimaryButton:pressed, #ValuesEvidenceButton:pressed, #ValuesDeclarationButton:pressed {
            background: #2D5A3D;
        }

        #SecondaryButton, #ValuesConflictButton {
            color: #315A42;
            background: #E8F5E9;
            border: 1px solid #C8E6C9;
        }

        #SecondaryButton:hover, #ValuesConflictButton:hover {
            background: #DDF0E0;
            border-color: #A8CFB1;
        }

        #ValuesEvidenceButton:disabled, #ValuesConflictButton:disabled {
            color: #8A9990;
            background: #EDF2EE;
            border-color: #D8E1DA;
        }

        #TextButton {
            color: #3D7052;
            background: transparent;
            border: none;
            padding: 5px 2px;
        }

        #TextButton:hover {
            color: #244F35;
            text-decoration: underline;
        }

        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 4px 1px;
        }

        QScrollBar::handle:vertical {
            background: #B7CDBD;
            border-radius: 4px;
            min-height: 28px;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0;
        }
    )");
}
