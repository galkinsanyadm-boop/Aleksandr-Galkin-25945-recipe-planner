#include "main_window.h"
#include "storage.h"

#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QPalette>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStyleOptionComboBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTest>
#include <gtest/gtest.h>

namespace meals {

namespace {

template <typename Widget>
Widget* control(MainWindow& window, const char* name)
{
    return window.findChild<Widget*>(QString::fromLatin1(name));
}

TEST(WindowTest, ShowsValidationAndAddsRecipeToCatalog)
{
    Storage storage(QStringLiteral(":memory:"));
    MainWindow window(storage);
    QPushButton* newRecipe = control<QPushButton>(window, "newRecipeButton");
    QPushButton* saveRecipe = control<QPushButton>(window, "saveRecipeButton");
    QPushButton* addIngredient = control<QPushButton>(window, "addIngredientButton");
    QLabel* status = control<QLabel>(window, "recipeStatus");
    QListWidget* catalog = control<QListWidget>(window, "recipeList");
    QLineEdit* name = control<QLineEdit>(window, "recipeName");
    QTableWidget* ingredients = control<QTableWidget>(window, "ingredientTable");
    QPlainTextEdit* instructions = control<QPlainTextEdit>(window, "recipeInstructions");
    QPlainTextEdit* details = control<QPlainTextEdit>(window, "recipeDetails");
    QComboBox* choices = control<QComboBox>(window, "recipeChoice");
    ASSERT_TRUE(newRecipe && saveRecipe && addIngredient && status && catalog && name &&
                ingredients && instructions && details && choices);

    window.show();
    QApplication::processEvents();
    QTest::mouseClick(newRecipe, Qt::LeftButton);
    EXPECT_FALSE(newRecipe->isEnabled());
    name->setText(QStringLiteral("Каша"));
    instructions->setPlainText(QStringLiteral("Варить пять минут.\nДать настояться."));
    ASSERT_EQ(ingredients->rowCount(), 1);
    ingredients->item(0, 0)->setText(QStringLiteral("Овсянка"));
    ingredients->item(0, 1)->setText(QStringLiteral("abc"));
    ingredients->item(0, 2)->setText(QStringLiteral("г"));
    saveRecipe->click();
    EXPECT_TRUE(status->text().contains(QStringLiteral("количество")));
    EXPECT_EQ(catalog->count(), 0);
    EXPECT_TRUE(storage.loadRecipes().empty());

    ingredients->item(0, 1)->setText(QStringLiteral("100"));
    addIngredient->click();
    ASSERT_EQ(ingredients->rowCount(), 2);
    ingredients->item(1, 0)->setText(QStringLiteral("Молоко"));
    ingredients->item(1, 1)->setText(QStringLiteral("0,5"));
    ingredients->item(1, 2)->setText(QStringLiteral("л"));
    addIngredient->click();
    saveRecipe->click();

    ASSERT_EQ(catalog->count(), 1);
    ASSERT_NE(catalog->currentItem(), nullptr);
    EXPECT_EQ(catalog->currentItem()->text(), QStringLiteral("Каша"));
    EXPECT_TRUE(details->toPlainText().contains(QStringLiteral("Овсянка")));
    EXPECT_TRUE(details->toPlainText().contains(QStringLiteral("Дать настояться.")));
    EXPECT_EQ(choices->count(), 2);
    EXPECT_EQ(status->text(), QStringLiteral("Рецепт сохранён."));
    const std::vector<Recipe> saved = storage.loadRecipes();
    ASSERT_EQ(saved.size(), 1U);
    ASSERT_EQ(saved[0].ingredients().size(), 2U);
    EXPECT_DOUBLE_EQ(saved[0].ingredients()[1].quantity, 0.5);
}

TEST(WindowTest, CancelsDraftAndSavesRecipeWithoutInstructions)
{
    Storage storage(QStringLiteral(":memory:"));
    MainWindow window(storage);
    QPushButton* newRecipe = control<QPushButton>(window, "newRecipeButton");
    QPushButton* saveRecipe = control<QPushButton>(window, "saveRecipeButton");
    QPushButton* cancel = control<QPushButton>(window, "cancelRecipeButton");
    QPushButton* addIngredient = control<QPushButton>(window, "addIngredientButton");
    QPushButton* removeIngredient = control<QPushButton>(window, "removeIngredientButton");
    QLabel* status = control<QLabel>(window, "recipeStatus");
    QListWidget* catalog = control<QListWidget>(window, "recipeList");
    QLineEdit* name = control<QLineEdit>(window, "recipeName");
    QTableWidget* ingredients = control<QTableWidget>(window, "ingredientTable");
    QPlainTextEdit* instructions = control<QPlainTextEdit>(window, "recipeInstructions");
    QPlainTextEdit* details = control<QPlainTextEdit>(window, "recipeDetails");
    ASSERT_TRUE(newRecipe && saveRecipe && cancel && addIngredient && removeIngredient &&
                status && catalog && name && ingredients && instructions && details);

    newRecipe->click();
    name->setText(QStringLiteral("Черновик"));
    instructions->setPlainText(QStringLiteral("Черновой текст"));
    ASSERT_EQ(ingredients->currentRow(), 0);
    removeIngredient->click();
    EXPECT_EQ(ingredients->rowCount(), 1);
    addIngredient->click();
    ASSERT_EQ(ingredients->rowCount(), 2);
    ingredients->setCurrentItem(nullptr);
    ASSERT_EQ(ingredients->currentRow(), -1);
    removeIngredient->click();
    EXPECT_EQ(ingredients->rowCount(), 2);
    ingredients->setCurrentCell(1, 0);
    removeIngredient->click();
    EXPECT_EQ(ingredients->rowCount(), 1);
    cancel->click();
    EXPECT_TRUE(newRecipe->isEnabled());
    EXPECT_TRUE(storage.loadRecipes().empty());

    newRecipe->click();
    EXPECT_TRUE(name->text().isEmpty());
    EXPECT_TRUE(instructions->toPlainText().isEmpty());
    name->setText(QStringLiteral("Чай"));
    ingredients->item(0, 1)->setText(QStringLiteral("2"));
    saveRecipe->click();
    EXPECT_TRUE(status->text().contains(QStringLiteral("название ингредиента")));
    ingredients->item(0, 1)->setText(QString());
    ingredients->item(0, 2)->setText(QStringLiteral("г"));
    saveRecipe->click();
    EXPECT_TRUE(status->text().contains(QStringLiteral("количество")));
    ingredients->item(0, 0)->setText(QStringLiteral("Чайный лист"));
    ingredients->item(0, 1)->setText(QStringLiteral("-1"));
    saveRecipe->click();
    EXPECT_TRUE(status->text().contains(QStringLiteral("положительным")));
    EXPECT_EQ(catalog->count(), 0);

    ingredients->item(0, 1)->setText(QStringLiteral("2"));
    saveRecipe->click();
    ASSERT_EQ(catalog->count(), 1);
    EXPECT_TRUE(details->toPlainText().contains(QStringLiteral("Чайный лист")));
    EXPECT_FALSE(details->toPlainText().contains(QStringLiteral("Приготовление")));
    const std::vector<Recipe> saved = storage.loadRecipes();
    ASSERT_EQ(saved.size(), 1U);
    EXPECT_TRUE(saved[0].instructions().empty());
}

TEST(WindowTest, AssignsReplacesAndRemovesMealInBothViews)
{
    Storage storage(QStringLiteral(":memory:"));
    const Recipe porridge = storage.addRecipe(Recipe(0, "Каша", {{"Овёс", 100, "г"}}, "Варить"));
    const Recipe omelette = storage.addRecipe(Recipe(0, "Омлет", {{"Яйцо", 2, "шт."}}, "Пожарить"));
    MainWindow window(storage);
    QTabWidget* tabs = control<QTabWidget>(window, "mainTabs");
    QComboBox* days = control<QComboBox>(window, "dayChoice");
    QComboBox* views = control<QComboBox>(window, "viewChoice");
    QComboBox* meals = control<QComboBox>(window, "mealChoice");
    QComboBox* recipes = control<QComboBox>(window, "recipeChoice");
    QPushButton* assign = control<QPushButton>(window, "saveMealButton");
    QPushButton* remove = control<QPushButton>(window, "removeMealButton");
    QTableWidget* menu = control<QTableWidget>(window, "menuTable");
    ASSERT_TRUE(tabs && days && views && meals && recipes && assign && remove && menu);

    tabs->setCurrentIndex(1);
    const int day = 2;
    const MealType meal = MealType::Lunch;
    const int mealRow = static_cast<int>(meal);
    days->setCurrentIndex(day);
    meals->setCurrentIndex(mealRow);
    ASSERT_EQ(menu->rowCount(), MealsPerDay);
    EXPECT_FALSE(assign->isEnabled());
    EXPECT_FALSE(remove->isEnabled());

    recipes->setCurrentIndex(recipes->findData(porridge.id()));
    ASSERT_TRUE(assign->isEnabled());
    assign->click();
    EXPECT_EQ(storage.loadPlan().recipeId(day, meal), porridge.id());
    ASSERT_NE(menu->item(mealRow, 1), nullptr);
    EXPECT_EQ(menu->item(mealRow, 1)->text(), QStringLiteral("Каша"));
    EXPECT_TRUE(remove->isEnabled());

    views->setCurrentIndex(1);
    ASSERT_EQ(menu->rowCount(), DaysPerWeek);
    ASSERT_NE(menu->item(day, mealRow + 1), nullptr);
    EXPECT_EQ(menu->item(day, mealRow + 1)->text(), QStringLiteral("Каша"));
    recipes->setCurrentIndex(recipes->findData(omelette.id()));
    assign->click();
    EXPECT_EQ(storage.loadPlan().recipeId(day, meal), omelette.id());
    ASSERT_NE(menu->item(day, mealRow + 1), nullptr);
    EXPECT_EQ(menu->item(day, mealRow + 1)->text(), QStringLiteral("Омлет"));

    days->setCurrentIndex(day + 1);
    EXPECT_EQ(recipes->currentData().toInt(), 0);
    days->setCurrentIndex(day);
    EXPECT_EQ(recipes->currentData().toInt(), omelette.id());
    views->setCurrentIndex(0);
    ASSERT_NE(menu->item(mealRow, 1), nullptr);
    EXPECT_EQ(menu->item(mealRow, 1)->text(), QStringLiteral("Омлет"));

    MainWindow reopened(storage);
    QComboBox* reopenedDays = control<QComboBox>(reopened, "dayChoice");
    QTableWidget* reopenedMenu = control<QTableWidget>(reopened, "menuTable");
    ASSERT_TRUE(reopenedDays && reopenedMenu);
    reopenedDays->setCurrentIndex(day);
    ASSERT_NE(reopenedMenu->item(mealRow, 1), nullptr);
    EXPECT_EQ(reopenedMenu->item(mealRow, 1)->text(), QStringLiteral("Омлет"));

    remove->click();
    EXPECT_EQ(storage.loadPlan().recipeId(day, meal), 0);
    EXPECT_FALSE(remove->isEnabled());
    ASSERT_NE(menu->item(mealRow, 1), nullptr);
    EXPECT_EQ(menu->item(mealRow, 1)->text(), QStringLiteral("—"));
}

TEST(WindowTest, PlannerDropdownsShowReadableListsAtMinimumWindowSize)
{
    Storage storage(QStringLiteral(":memory:"));
    storage.addRecipe(Recipe(0, "Овсяная каша с яблоком и корицей", {{"Овёс", 100, "г"}}, ""));
    MainWindow window(storage);
    QPalette darkPalette = window.palette();
    darkPalette.setColor(QPalette::Base, QColor("#202020"));
    darkPalette.setColor(QPalette::Text, QColor("#eeeeee"));
    window.setPalette(darkPalette);
    QTabWidget* tabs = control<QTabWidget>(window, "mainTabs");
    QComboBox* recipes = control<QComboBox>(window, "recipeChoice");
    ASSERT_TRUE(tabs && recipes);
    tabs->setCurrentIndex(1);
    window.resize(window.minimumSize());
    window.show();
    QApplication::processEvents();

    const char* names[] = {"dayChoice", "viewChoice", "mealChoice", "recipeChoice"};
    for (const char* name : names) {
        SCOPED_TRACE(name);
        QComboBox* choice = control<QComboBox>(window, name);
        ASSERT_NE(choice, nullptr);
        ASSERT_GT(choice->count(), 1);

        const QFontMetrics labelFont = choice->fontMetrics();
        int widest = 0;
        for (int index = 1; index < choice->count(); ++index) {
            if (labelFont.horizontalAdvance(choice->itemText(index)) >
                labelFont.horizontalAdvance(choice->itemText(widest))) {
                widest = index;
            }
        }
        choice->setCurrentIndex(widest);

        QStyleOptionComboBox option;
        option.initFrom(choice);
        option.frame = choice->hasFrame();
        option.currentText = choice->currentText();
        QStyle* style = choice->style();
        EXPECT_EQ(style->styleHint(QStyle::SH_ComboBox_Popup, &option, choice), 0);
        if (choice != recipes) {
            const QRect field = style->subControlRect(QStyle::CC_ComboBox, &option,
                                                       QStyle::SC_ComboBoxEditField, choice);
            EXPECT_GE(field.width(), labelFont.horizontalAdvance(option.currentText));
        } else {
            EXPECT_TRUE(choice->toolTip().contains(option.currentText));
        }

        choice->showPopup();
        QApplication::processEvents();
        QListView* popup = qobject_cast<QListView*>(choice->view());
        ASSERT_NE(popup, nullptr);
        EXPECT_TRUE(popup->isVisible());
        EXPECT_GE(popup->viewport()->width(), popup->sizeHintForColumn(0));

        const QPalette palette = popup->palette();
        EXPECT_EQ(palette.color(QPalette::Base), QColor("#ffffff"));
        EXPECT_EQ(palette.color(QPalette::Text), QColor("#232c25"));
        const QColor highlight = palette.color(QPalette::Highlight);
        EXPECT_NE(highlight, palette.color(QPalette::Base));
        EXPECT_GT(qGray(highlight.rgb()) - qGray(palette.color(QPalette::HighlightedText).rgb()), 100);
        choice->hidePopup();
    }
}

TEST(WindowTest, ReportsWriteErrorsWithoutChangingCatalogOrMenu)
{
    const QStringList previousConnections = QSqlDatabase::connectionNames();
    Storage storage(QStringLiteral(":memory:"));
    const Recipe recipe = storage.addRecipe(Recipe(0, "Чай", {{"Чайный лист", 2, "г"}}, ""));
    MainWindow window(storage);
    QStringList connections = QSqlDatabase::connectionNames();
    for (const QString& connection : previousConnections) {
        connections.removeAll(connection);
    }
    ASSERT_EQ(connections.size(), 1);
    QSqlQuery query(QSqlDatabase::database(connections.front()));
    ASSERT_TRUE(query.exec(QStringLiteral("PRAGMA query_only = ON")));

    QPushButton* newRecipe = control<QPushButton>(window, "newRecipeButton");
    QPushButton* saveRecipe = control<QPushButton>(window, "saveRecipeButton");
    QPushButton* saveMeal = control<QPushButton>(window, "saveMealButton");
    QLabel* recipeStatus = control<QLabel>(window, "recipeStatus");
    QLabel* plannerStatus = control<QLabel>(window, "plannerStatus");
    QListWidget* catalog = control<QListWidget>(window, "recipeList");
    QLineEdit* name = control<QLineEdit>(window, "recipeName");
    QTableWidget* ingredients = control<QTableWidget>(window, "ingredientTable");
    QComboBox* choices = control<QComboBox>(window, "recipeChoice");
    QTableWidget* menu = control<QTableWidget>(window, "menuTable");
    ASSERT_TRUE(newRecipe && saveRecipe && saveMeal && recipeStatus && plannerStatus &&
                catalog && name && ingredients && choices && menu);

    newRecipe->click();
    name->setText(QStringLiteral("Кофе"));
    ingredients->item(0, 0)->setText(QStringLiteral("Кофейное зерно"));
    ingredients->item(0, 1)->setText(QStringLiteral("10"));
    ingredients->item(0, 2)->setText(QStringLiteral("г"));
    saveRecipe->click();
    EXPECT_EQ(recipeStatus->text(), QStringLiteral("Не удалось сохранить рецепт."));
    EXPECT_EQ(catalog->count(), 1);
    EXPECT_EQ(choices->count(), 2);
    EXPECT_EQ(storage.loadRecipes().size(), 1U);

    choices->setCurrentIndex(choices->findData(recipe.id()));
    saveMeal->click();
    EXPECT_EQ(plannerStatus->text(), QStringLiteral("Не удалось сохранить план питания."));
    EXPECT_EQ(storage.loadPlan().recipeId(0, MealType::Breakfast), 0);
    ASSERT_NE(menu->item(0, 1), nullptr);
    EXPECT_EQ(menu->item(0, 1)->text(), QStringLiteral("—"));
}

}

}
