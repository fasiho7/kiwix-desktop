#include "contentmanagerside.h"
#include "ui_contentmanagerside.h"
#include "kiwixapp.h"
#include "kiwixchoicebox.h"
#include <QLocale>
#include <QDebug>

#include "klistwidgetitem.h"
#include <kiwix/i18n.h>

ContentManagerSide::ContentManagerSide(QWidget *parent) :
    QWidget(parent),
    mp_ui(new Ui::contentmanagerside)
{
    setFocusPolicy(Qt::FocusPolicy::StrongFocus);
    mp_ui->setupUi(this);
    auto applyStyle = [this]() {
        this->setStyleSheet(themeAwareCss(":/css/contentmanagerside.css"));
    };
    applyStyle();
    connect(KiwixApp::instance()->getSettingsManager(), &SettingsManager::themeChanged,
            this, [applyStyle](SettingsManager::Theme) { applyStyle(); });

    mp_ui->buttonGroup->setId(mp_ui->allFileButton, CatalogButtonId::ALL);
    mp_ui->buttonGroup->setId(mp_ui->localFileButton, CatalogButtonId::LOCAL);
    connect(mp_ui->buttonGroup, QOverload<QAbstractButton *>::of(&QButtonGroup::buttonClicked), [=](QAbstractButton *btn) {
        const auto id = mp_ui->buttonGroup->id(btn);
        mp_contentManager->setLocal(id == CatalogButtonId::LOCAL);
    });

    connect(mp_ui->allFileButton, &QRadioButton::toggled,
            this, [=](bool checked) { mp_ui->allFileButton->setStyleSheet(
                    checked ? "*{font-weight: bold}" : "");});
    connect(mp_ui->localFileButton, &QRadioButton::toggled,
            this, [=](bool checked) { mp_ui->localFileButton->setStyleSheet(
                    checked ?"*{font-weight: bold}" : "");});

    mp_ui->allFileButton->setText(gt("online-files"));
    mp_ui->localFileButton ->setText(gt("local-files"));

    mp_categories = mp_ui->categories;
    mp_categories->setType("category");

    mp_languages = mp_ui->languages;
    mp_languages->setType("language");

    mp_contentType = mp_ui->contentType;
    mp_contentType->setType("content-type");

    auto searcher = mp_ui->searcher;
    searcher->setPlaceholderText(gt("search-files"));
    QAction *searchIcon = searcher->addAction(themeAwareIcon("search"), QLineEdit::LeadingPosition);
    connect(KiwixApp::instance()->getSettingsManager(), &SettingsManager::themeChanged,
            searchIcon, [searchIcon](SettingsManager::Theme) {
        searchIcon->setIcon(themeAwareIcon("search"));
    });
    connect(searcher, &QLineEdit::textChanged, [searcher](){
        KiwixApp::instance()->getContentManager()->setSearch(searcher->text());
    });

    FilterList contentTypeList = {
      {gt("pictures"), "_pictures:yes"},
      {gt("no-pictures"), "_pictures:no"},
      {gt("videos"), "_videos:yes"},
      {gt("no-videos"), "_videos:no"},
      {gt("details"), "_details:yes"},
      {gt("no-details"), "_details:no"}
    };

    mp_contentType->setSelections(contentTypeList, KiwixApp::instance()->getSettingsManager()->getContentType());

    setCategories(KiwixApp::instance()->getContentManager()->getCategories());
    setLanguages(KiwixApp::instance()->getContentManager()->getLanguages());
    connect(KiwixApp::instance()->getContentManager(), &ContentManager::categoriesLoaded, this, &ContentManagerSide::setCategories);
    connect(KiwixApp::instance()->getContentManager(), &ContentManager::languagesLoaded, this, &ContentManagerSide::setLanguages);
}

ContentManagerSide::~ContentManagerSide()
{
    delete mp_ui;
}

void ContentManagerSide::setContentManager(ContentManager *contentManager)
{
    mp_contentManager = contentManager;
    const auto isLocal = mp_contentManager->isLocal();
    const auto checkedButton = mp_ui->buttonGroup->button(isLocal == CatalogButtonId::LOCAL);
    checkedButton->setChecked(true);
    checkedButton->setStyleSheet("*{font-weight: bold}");
    connect(mp_languages, &KiwixChoiceBox::choiceUpdated, this, [=](FilterList values) {
        mp_contentManager->setCurrentLanguage(values);
    });
    connect(mp_categories, &KiwixChoiceBox::choiceUpdated, this, [=](FilterList values) {
        QStringList categoryList;
        for (const auto& pair : values)
            categoryList.append(pair.second);
        mp_contentManager->setCurrentCategoryFilter(categoryList);
    });
    connect(mp_contentType, &KiwixChoiceBox::choiceUpdated, this, [=](FilterList values) {
        mp_contentManager->setCurrentContentTypeFilter(values);
    });
}

namespace
{

/* Returns the label to display for a category. When the catalog provides a
   label that differs from the category id it is used as is (it may already
   be localised, see kiwix/libkiwix#844); otherwise the category id is
   translated locally, which is also the only option for local books whose
   categories don't come from a remote feed. */
QString categoryDisplayName(const QString& label, const QString& id)
{
    if (!label.isEmpty() && label != id) {
        return label;
    }
    const auto lang = QLocale().name().split('_')[0].toStdString();
    return QString::fromStdString(kiwix::translateBookCategory(lang, id.toStdString()));
}

KiwixChoiceBox::SelectionList getCategorySelectionList(const ContentManager::CategoryList& categories)
{
    KiwixChoiceBox::SelectionList sList;
    for (const auto& category : categories) {
        sList.append({categoryDisplayName(category.first, category.second), category.second});
    }
    return sList;
}

}

void ContentManagerSide::setCategories(ContentManager::CategoryList categories)
{
    auto categorySelections = getCategorySelectionList(categories);

    /* The categories stored in the settings are identifiers only: look up
       their labels in the freshly loaded list when possible so that the
       pre-selected entries display the same text as the available ones. */
    ContentManager::CategoryList storedCategories;
    const auto storedIds = KiwixApp::instance()->getSettingsManager()->getCategoryList();
    for (const auto& id : storedIds) {
        QString label;
        for (const auto& category : categories) {
            if (category.second == id) {
                label = category.first;
                break;
            }
        }
        storedCategories.append({label, id});
    }
    auto defaultSelections = getCategorySelectionList(storedCategories);
    mp_categories->setSelections(categorySelections, defaultSelections);
}

void ContentManagerSide::setLanguages(ContentManager::LanguageList langList)
{
    mp_languages->setSelections(langList, KiwixApp::instance()->getSettingsManager()->getLanguageList());
}
