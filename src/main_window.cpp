#include "main_window.h"
#include "storage.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QStackedWidget>
#include <QStringList>
#include <QTabWidget>
#include <QTableWidget>
#include <QVariant>
#include <QVBoxLayout>

#include <stdexcept>

namespace meals {

namespace {

void showStatus(QLabel* label, const QString& message, bool error = false)
{
    label->setStyleSheet(error ? QStringLiteral("color: #a62a26;")
                               : QStringLiteral("color: #356148;"));
    label->setText(message);
}

}

MainWindow::MainWindow(Storage& storage, QWidget* parent)
    : QMainWindow(parent), storage_(storage), recipes_(storage.loadRecipes()),
      plan_(storage.loadPlan())
{
    setWindowTitle(tr("Менеджер рецептов и планировщик питания"));
    resize(890, 650);
    setMinimumSize(710, 560);

    QWidget* content = new QWidget(this);
    content->setObjectName(QStringLiteral("mainContent"));
    QVBoxLayout* layout = new QVBoxLayout(content);
    layout->setContentsMargins(22, 17, 22, 20);
    layout->setSpacing(12);

    QLabel* heading = new QLabel(tr("Рецепты и план питания"), content);
    heading->setObjectName(QStringLiteral("windowHeading"));
    layout->addWidget(heading);
    QTabWidget* tabs = new QTabWidget(content);
    tabs->setObjectName(QStringLiteral("mainTabs"));
    tabs->addTab(createRecipePage(), tr("Рецепты"));
    tabs->addTab(createPlannerPage(), tr("План питания"));
    layout->addWidget(tabs, 1);
    setCentralWidget(content);

    setStyleSheet(QStringLiteral(R"(
        QWidget#mainContent, QWidget#recipePage, QWidget#plannerPage {
            background: #f6f7f4;
        }
        QLabel { color: #232c25; }
        QLabel#windowHeading { font-size: 25px; font-weight: bold; }
        QLabel#recipeTitle { font-size: 19px; font-weight: bold; }
        QTabWidget::pane { border: 1px solid #d8dfd7; }
        QTabBar::tab { background: #e9ede8; color: #26322a; padding: 9px 19px; }
        QTabBar::tab:selected { background: #ffffff; color: #254e37; }
        QListWidget, QTableWidget, QLineEdit, QPlainTextEdit, QComboBox {
            background: #ffffff;
            color: #232c25;
            border: 1px solid #cfd9d0;
            border-radius: 4px;
            selection-background-color: #dcebe1;
            selection-color: #203628;
        }
        QLineEdit { min-height: 24px; padding: 2px 6px; }
        QComboBox {
            /* Keep the popup in Qt so it uses the window palette. */
            combobox-popup: 0;
            min-height: 24px;
            padding: 2px 24px 2px 8px;
        }
        QComboBox QAbstractItemView {
            background-color: #ffffff;
            color: #232c25;
            border: 1px solid #cfd9d0;
            selection-background-color: #dcebe1;
            selection-color: #203628;
        }
        QPlainTextEdit { padding: 4px; }
        QListWidget::item { padding: 7px 6px; }
        QTableWidget { gridline-color: #e2e9e3; }
        QHeaderView::section {
            background: #e9ede8;
            color: #26322a;
            padding: 6px;
            border: 0;
        }
        QPushButton {
            background: #ffffff;
            color: #253b2e;
            border: 1px solid #c6d4c9;
            border-radius: 5px;
            padding: 5px 11px;
            min-height: 19px;
        }
        QPushButton:hover { background: #edf3ee; }
        QPushButton[primary="true"] { background: #3c674c; color: #ffffff; }
        QPushButton[primary="true"]:hover { background: #31543e; }
        QPushButton:disabled { background: #e9ede8; color: #66726a; }
    )"));

    for (const Recipe& recipe : recipes_) {
        addRecipeToLists(recipe);
    }
    if (!recipes_.empty()) {
        recipeList_->setCurrentRow(0);
    }
    showRecipe();
    updateMealChoice();
    updateMenu();
}

QWidget* MainWindow::createRecipePage()
{
    QWidget* page = new QWidget;
    page->setObjectName(QStringLiteral("recipePage"));
    QVBoxLayout* pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(14, 13, 14, 10);
    QHBoxLayout* columns = new QHBoxLayout;
    columns->setSpacing(14);
    pageLayout->addLayout(columns, 1);

    QVBoxLayout* listLayout = new QVBoxLayout;
    listLayout->addWidget(new QLabel(tr("Каталог"), page));
    recipeList_ = new QListWidget(page);
    recipeList_->setObjectName(QStringLiteral("recipeList"));
    recipeList_->setMinimumWidth(190);
    listLayout->addWidget(recipeList_, 1);
    newRecipeButton_ = new QPushButton(tr("Добавить рецепт"), page);
    newRecipeButton_->setObjectName(QStringLiteral("newRecipeButton"));
    newRecipeButton_->setProperty("primary", true);
    listLayout->addWidget(newRecipeButton_);
    columns->addLayout(listLayout, 1);

    recipePages_ = new QStackedWidget(page);
    columns->addWidget(recipePages_, 3);
    QWidget* detailPage = new QWidget(recipePages_);
    QVBoxLayout* detailLayout = new QVBoxLayout(detailPage);
    detailLayout->setContentsMargins(0, 0, 0, 0);
    recipeTitle_ = new QLabel(detailPage);
    recipeTitle_->setObjectName(QStringLiteral("recipeTitle"));
    recipeTitle_->setTextFormat(Qt::PlainText);
    recipeTitle_->setWordWrap(true);
    detailLayout->addWidget(recipeTitle_);
    recipeDetails_ = new QPlainTextEdit(detailPage);
    recipeDetails_->setObjectName(QStringLiteral("recipeDetails"));
    recipeDetails_->setReadOnly(true);
    detailLayout->addWidget(recipeDetails_, 1);
    recipePages_->addWidget(detailPage);

    QWidget* form = new QWidget(recipePages_);
    QVBoxLayout* formLayout = new QVBoxLayout(form);
    formLayout->setContentsMargins(0, 0, 0, 0);
    recipeName_ = new QLineEdit(form);
    recipeName_->setObjectName(QStringLiteral("recipeName"));
    QFormLayout* nameLayout = new QFormLayout;
    nameLayout->addRow(tr("Название"), recipeName_);
    formLayout->addLayout(nameLayout);

    formLayout->addWidget(new QLabel(tr("Ингредиенты"), form));
    ingredients_ = new QTableWidget(0, 3, form);
    ingredients_->setObjectName(QStringLiteral("ingredientTable"));
    ingredients_->setHorizontalHeaderLabels({tr("Ингредиент"), tr("Количество"), tr("Ед. изм.")});
    ingredients_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ingredients_->verticalHeader()->hide();
    formLayout->addWidget(ingredients_, 2);
    QPushButton* addIngredient = new QPushButton(tr("Добавить строку"), form);
    addIngredient->setObjectName(QStringLiteral("addIngredientButton"));
    QPushButton* removeIngredient = new QPushButton(tr("Убрать строку"), form);
    removeIngredient->setObjectName(QStringLiteral("removeIngredientButton"));
    QHBoxLayout* ingredientActions = new QHBoxLayout;
    ingredientActions->addWidget(addIngredient);
    ingredientActions->addWidget(removeIngredient);
    ingredientActions->addStretch();
    formLayout->addLayout(ingredientActions);

    QLabel* instructionsLabel = new QLabel(tr("Приготовление"), form);
    instructions_ = new QPlainTextEdit(form);
    instructions_->setObjectName(QStringLiteral("recipeInstructions"));
    instructionsLabel->setBuddy(instructions_);
    formLayout->addWidget(instructionsLabel);
    formLayout->addWidget(instructions_, 1);

    QPushButton* submit = new QPushButton(tr("Сохранить рецепт"), form);
    submit->setObjectName(QStringLiteral("saveRecipeButton"));
    submit->setProperty("primary", true);
    QPushButton* cancel = new QPushButton(tr("Отмена"), form);
    cancel->setObjectName(QStringLiteral("cancelRecipeButton"));
    QHBoxLayout* formActions = new QHBoxLayout;
    formActions->addStretch();
    formActions->addWidget(cancel);
    formActions->addWidget(submit);
    formLayout->addLayout(formActions);
    recipePages_->addWidget(form);

    recipeStatus_ = new QLabel(page);
    recipeStatus_->setObjectName(QStringLiteral("recipeStatus"));
    recipeStatus_->setTextFormat(Qt::PlainText);
    recipeStatus_->setWordWrap(true);
    pageLayout->addWidget(recipeStatus_);

    connect(newRecipeButton_, &QPushButton::clicked, this, &MainWindow::beginRecipe);
    connect(recipeList_, &QListWidget::currentItemChanged, this, &MainWindow::showRecipe);
    connect(addIngredient, &QPushButton::clicked, this, &MainWindow::addIngredientRow);
    connect(removeIngredient, &QPushButton::clicked, this, [this] {
        if (ingredients_->currentRow() >= 0 && ingredients_->rowCount() > 1) {
            ingredients_->removeRow(ingredients_->currentRow());
        }
    });
    connect(cancel, &QPushButton::clicked, this, [this] {
        closeRecipeForm();
        recipeStatus_->clear();
    });
    connect(submit, &QPushButton::clicked, this, &MainWindow::saveRecipe);
    return page;
}

QWidget* MainWindow::createPlannerPage()
{
    QWidget* page = new QWidget;
    page->setObjectName(QStringLiteral("plannerPage"));
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(14, 13, 14, 10);
    layout->setSpacing(9);

    dayChoice_ = new QComboBox(page);
    dayChoice_->setObjectName(QStringLiteral("dayChoice"));
    dayChoice_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    dayChoice_->setMinimumContentsLength(13);
    for (int day = 0; day < DaysPerWeek; ++day) {
        dayChoice_->addItem(QString::fromUtf8(dayName(day)));
    }
    viewChoice_ = new QComboBox(page);
    viewChoice_->setObjectName(QStringLiteral("viewChoice"));
    viewChoice_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    viewChoice_->setMinimumContentsLength(8);
    viewChoice_->addItems({tr("День"), tr("Неделя")});
    QLabel* dayLabel = new QLabel(tr("День"), page);
    dayLabel->setBuddy(dayChoice_);
    QLabel* viewLabel = new QLabel(tr("Вид меню"), page);
    viewLabel->setBuddy(viewChoice_);
    QHBoxLayout* options = new QHBoxLayout;
    options->addWidget(dayLabel);
    options->addWidget(dayChoice_);
    options->addStretch();
    options->addWidget(viewLabel);
    options->addWidget(viewChoice_);
    layout->addLayout(options);

    menuTable_ = new QTableWidget(page);
    menuTable_->setObjectName(QStringLiteral("menuTable"));
    menuTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    menuTable_->setSelectionMode(QAbstractItemView::NoSelection);
    menuTable_->verticalHeader()->hide();
    menuTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    layout->addWidget(menuTable_, 1);

    mealChoice_ = new QComboBox(page);
    mealChoice_->setObjectName(QStringLiteral("mealChoice"));
    mealChoice_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    for (int meal = 0; meal < MealsPerDay; ++meal) {
        mealChoice_->addItem(QString::fromUtf8(mealName(static_cast<MealType>(meal))));
    }
    recipeChoice_ = new QComboBox(page);
    recipeChoice_->setObjectName(QStringLiteral("recipeChoice"));
    recipeChoice_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    recipeChoice_->setMinimumContentsLength(14);
    recipeChoice_->addItem(tr("Выберите рецепт"), 0);
    saveMealButton_ = new QPushButton(tr("Назначить"), page);
    saveMealButton_->setObjectName(QStringLiteral("saveMealButton"));
    saveMealButton_->setProperty("primary", true);
    removeMealButton_ = new QPushButton(tr("Убрать блюдо"), page);
    removeMealButton_->setObjectName(QStringLiteral("removeMealButton"));

    QLabel* mealLabel = new QLabel(tr("Приём пищи"), page);
    mealLabel->setBuddy(mealChoice_);
    QLabel* recipeLabel = new QLabel(tr("Рецепт"), page);
    recipeLabel->setBuddy(recipeChoice_);
    QHBoxLayout* assignment = new QHBoxLayout;
    assignment->addWidget(mealLabel);
    assignment->addWidget(mealChoice_);
    assignment->addWidget(recipeLabel);
    assignment->addWidget(recipeChoice_, 1);
    assignment->addWidget(saveMealButton_);
    assignment->addWidget(removeMealButton_);
    layout->addLayout(assignment);

    plannerStatus_ = new QLabel(page);
    plannerStatus_->setObjectName(QStringLiteral("plannerStatus"));
    plannerStatus_->setTextFormat(Qt::PlainText);
    plannerStatus_->setWordWrap(true);
    layout->addWidget(plannerStatus_);

    connect(dayChoice_, &QComboBox::currentIndexChanged, this, [this] {
        updateMealChoice();
        updateMenu();
        plannerStatus_->clear();
    });
    connect(viewChoice_, &QComboBox::currentIndexChanged, this, &MainWindow::updateMenu);
    connect(mealChoice_, &QComboBox::currentIndexChanged, this, [this] {
        updateMealChoice();
        plannerStatus_->clear();
    });
    connect(recipeChoice_, &QComboBox::currentIndexChanged, this, [this] {
        saveMealButton_->setEnabled(recipeChoice_->currentData().toInt() > 0);
        recipeChoice_->setToolTip(recipeChoice_->currentData(Qt::ToolTipRole).toString());
    });
    connect(saveMealButton_, &QPushButton::clicked, this, [this] {
        saveMeal(recipeChoice_->currentData().toInt());
    });
    connect(removeMealButton_, &QPushButton::clicked, this, [this] { saveMeal(0); });
    return page;
}

void MainWindow::addIngredientRow()
{
    const int row = ingredients_->rowCount();
    ingredients_->insertRow(row);
    for (int column = 0; column < ingredients_->columnCount(); ++column) {
        ingredients_->setItem(row, column, new QTableWidgetItem);
    }
    ingredients_->setCurrentCell(row, 0);
}

void MainWindow::beginRecipe()
{
    recipeName_->clear();
    ingredients_->setRowCount(0);
    addIngredientRow();
    instructions_->clear();
    recipeStatus_->clear();
    recipeList_->setEnabled(false);
    newRecipeButton_->setEnabled(false);
    recipePages_->setCurrentIndex(1);
    recipeName_->setFocus();
}

void MainWindow::closeRecipeForm()
{
    recipePages_->setCurrentIndex(0);
    recipeList_->setEnabled(true);
    newRecipeButton_->setEnabled(true);
}

void MainWindow::addRecipeToLists(const Recipe& recipe)
{
    const QString name = QString::fromStdString(recipe.name());
    QListWidgetItem* item = new QListWidgetItem(name);
    item->setData(Qt::UserRole, recipe.id());
    recipeList_->addItem(item);
    recipeChoice_->addItem(name, recipe.id());
    recipeChoice_->setItemData(recipeChoice_->count() - 1,
        QStringLiteral("<span>%1</span>").arg(name.toHtmlEscaped()), Qt::ToolTipRole);

    QAbstractItemView* popup = recipeChoice_->view();
    const int labelWidth = popup->fontMetrics().horizontalAdvance(name) + 28;
    const int screenWidth = recipeChoice_->screen()->availableGeometry().width();
    popup->setMinimumWidth(qMax(popup->minimumWidth(), qMin(labelWidth, screenWidth)));
}

void MainWindow::showRecipe()
{
    const QListWidgetItem* item = recipeList_->currentItem();
    const Recipe* recipe = item ? findRecipe(recipes_, item->data(Qt::UserRole).toInt()) : nullptr;
    if (!recipe) {
        recipeTitle_->setText(tr("Каталог пока пуст"));
        recipeDetails_->setPlainText(tr("Добавьте рецепт, чтобы включить его в меню."));
        return;
    }

    QStringList lines{tr("Ингредиенты")};
    for (const Ingredient& ingredient : recipe->ingredients()) {
        lines.append(tr("%1 — %2 %3").arg(QString::fromStdString(ingredient.name),
                                         QString::number(ingredient.quantity),
                                         QString::fromStdString(ingredient.unit)));
    }
    if (!recipe->instructions().empty()) {
        lines.append(QString());
        lines.append(tr("Приготовление"));
        lines.append(QString::fromStdString(recipe->instructions()));
    }
    recipeTitle_->setText(QString::fromStdString(recipe->name()));
    recipeDetails_->setPlainText(lines.join(QLatin1Char('\n')));
}

void MainWindow::saveRecipe()
{
    try {
        std::vector<Ingredient> ingredients;
        for (int row = 0; row < ingredients_->rowCount(); ++row) {
            const QString name = ingredients_->item(row, 0)->text().trimmed();
            QString quantity = ingredients_->item(row, 1)->text().trimmed();
            const QString unit = ingredients_->item(row, 2)->text().trimmed();
            if (name.isEmpty() && quantity.isEmpty() && unit.isEmpty()) {
                continue;
            }

            bool validQuantity = false;
            const double amount = quantity.replace(QLatin1Char(','), QLatin1Char('.'))
                                      .toDouble(&validQuantity);
            if (!validQuantity) {
                showStatus(recipeStatus_, tr("Введите количество в строке %1.").arg(row + 1), true);
                return;
            }
            ingredients.push_back({name.toStdString(), amount, unit.toStdString()});
        }

        const Recipe draft(0, recipeName_->text().trimmed().toStdString(), ingredients,
                           instructions_->toPlainText().trimmed().toStdString());
        const Recipe recipe = storage_.addRecipe(draft);
        recipes_.push_back(recipe);
        addRecipeToLists(recipe);
        recipeList_->setCurrentRow(recipeList_->count() - 1);
        closeRecipeForm();
        showStatus(recipeStatus_, tr("Рецепт сохранён."));
    } catch (const std::invalid_argument& error) {
        showStatus(recipeStatus_, QString::fromUtf8(error.what()), true);
    } catch (const std::runtime_error&) {
        showStatus(recipeStatus_, tr("Не удалось сохранить рецепт."), true);
    }
}

void MainWindow::updateMealChoice()
{
    const int currentId = plan_.recipeId(dayChoice_->currentIndex(),
                                        static_cast<MealType>(mealChoice_->currentIndex()));
    recipeChoice_->setCurrentIndex(recipeChoice_->findData(currentId));
    saveMealButton_->setEnabled(recipeChoice_->currentData().toInt() > 0);
    removeMealButton_->setEnabled(currentId > 0);
}

void MainWindow::updateMenu()
{
    const bool week = viewChoice_->currentIndex() == 1;
    const DayMenuView dayView;
    const WeekMenuView weekView;
    const MenuView& view = week ? static_cast<const MenuView&>(weekView) : dayView;
    const std::vector<MenuEntry> entries = view.entries(plan_, dayChoice_->currentIndex());

    menuTable_->clear();
    if (week) {
        QStringList titles{tr("День")};
        for (int meal = 0; meal < MealsPerDay; ++meal) {
            titles.append(QString::fromUtf8(mealName(static_cast<MealType>(meal))));
        }
        menuTable_->setColumnCount(1 + MealsPerDay);
        menuTable_->setRowCount(DaysPerWeek);
        menuTable_->setHorizontalHeaderLabels(titles);
        for (int day = 0; day < DaysPerWeek; ++day) {
            menuTable_->setItem(day, 0, new QTableWidgetItem(QString::fromUtf8(dayName(day))));
        }
    } else {
        menuTable_->setColumnCount(2);
        menuTable_->setRowCount(MealsPerDay);
        menuTable_->setHorizontalHeaderLabels({tr("Приём пищи"), tr("Блюдо")});
        for (int meal = 0; meal < MealsPerDay; ++meal) {
            menuTable_->setItem(meal, 0, new QTableWidgetItem(
                QString::fromUtf8(mealName(static_cast<MealType>(meal)))));
        }
    }

    for (const MenuEntry& entry : entries) {
        const int meal = static_cast<int>(entry.meal);
        const int row = week ? entry.day : meal;
        const int column = week ? meal + 1 : 1;
        const Recipe* recipe = findRecipe(recipes_, entry.recipeId);
        const QString name = recipe ? QString::fromStdString(recipe->name()) : tr("—");
        QTableWidgetItem* item = new QTableWidgetItem(name);
        item->setToolTip(name);
        menuTable_->setItem(row, column, item);
    }
}

void MainWindow::saveMeal(int recipeId)
{
    const int day = dayChoice_->currentIndex();
    const MealType meal = static_cast<MealType>(mealChoice_->currentIndex());
    try {
        storage_.saveMeal(day, meal, recipeId);
        plan_.setRecipe(day, meal, recipeId);
        updateMealChoice();
        updateMenu();
        showStatus(plannerStatus_, recipeId > 0 ? tr("Блюдо назначено.") : tr("Блюдо убрано."));
    } catch (const std::runtime_error&) {
        showStatus(plannerStatus_, tr("Не удалось сохранить план питания."), true);
    }
}

}
