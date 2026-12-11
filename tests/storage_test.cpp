#include "storage.h"

#include <QByteArray>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QTemporaryDir>
#include <QUuid>

#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <vector>

namespace meals {
namespace {

const Recipe toast(0, "Toast", {{"Bread", 1.0, "slice"}}, "Toast the bread.");
const Recipe rice(0, "Rice", {{"Rice", 60.0, "g"}}, "Boil the rice.");

testing::AssertionResult runSetupSql(const QString& path, std::initializer_list<QString> statements) {
    const QString connectionName = QUuid::createUuid().toString();
    testing::AssertionResult result = testing::AssertionSuccess();
    {
        QSqlDatabase database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        database.setDatabaseName(path);
        if (database.open()) {
            QSqlQuery query(database);
            for (const QString& statement : statements) {
                if (!query.exec(statement)) {
                    result = testing::AssertionFailure() << query.lastError().text().toStdString();
                    break;
                }
            }
        } else {
            result = testing::AssertionFailure() << database.lastError().text().toStdString();
        }
    }
    QSqlDatabase::removeDatabase(connectionName);
    return result;
}

TEST(StorageTest, StartsWithEmptyRecipeListAndMealPlan) {
    Storage storage(QStringLiteral(":memory:"));

    EXPECT_TRUE(storage.loadRecipes().empty());
    const MealPlan plan = storage.loadPlan();
    for (int day = 0; day < DaysPerWeek; ++day) {
        EXPECT_EQ(plan.recipeId(day, MealType::Breakfast), 0);
        EXPECT_EQ(plan.recipeId(day, MealType::Lunch), 0);
        EXPECT_EQ(plan.recipeId(day, MealType::Dinner), 0);
    }
}

TEST(StorageTest, ReloadsRecipesAndPlanAfterOpeningFileAgain) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("recipes.sqlite"));

    const Recipe porridge(0, u8"Овсяная каша", {
        {u8"Овсяные хлопья", 50.5, u8"г"},
        {u8"Молоко", 200.0, u8"мл"},
        {u8"Яблоко", 1.0, u8"шт."},
    }, u8"Смешать хлопья с молоком.\nДобавить яблоко 'по вкусу'.");
    const Recipe salad(0, u8"Салат", {{u8"Огурец", 1.0, u8"шт."}}, "");
    int porridgeId = 0;
    int saladId = 0;

    {
        Storage storage(path);
        const Recipe savedPorridge = storage.addRecipe(porridge);
        porridgeId = savedPorridge.id();
        saladId = storage.addRecipe(salad).id();
        ASSERT_GT(porridgeId, 0);
        ASSERT_GT(saladId, 0);
        ASSERT_NE(porridgeId, saladId);
        EXPECT_EQ(savedPorridge.name(), porridge.name());
        EXPECT_EQ(savedPorridge.instructions(), porridge.instructions());
        ASSERT_EQ(savedPorridge.ingredients().size(), porridge.ingredients().size());

        storage.saveMeal(0, MealType::Breakfast, porridgeId);
        storage.saveMeal(6, MealType::Dinner, saladId);
    }

    Storage reopenedStorage(path);
    const std::vector<Recipe> recipes = reopenedStorage.loadRecipes();
    ASSERT_EQ(recipes.size(), 2U);
    EXPECT_EQ(recipes[0].id(), porridgeId);
    EXPECT_EQ(recipes[0].name(), porridge.name());
    EXPECT_EQ(recipes[0].instructions(), porridge.instructions());
    const std::vector<Ingredient>& ingredients = recipes[0].ingredients();
    ASSERT_EQ(ingredients.size(), porridge.ingredients().size());
    for (std::size_t i = 0; i < ingredients.size(); ++i) {
        EXPECT_EQ(ingredients[i].name, porridge.ingredients()[i].name);
        EXPECT_DOUBLE_EQ(ingredients[i].quantity, porridge.ingredients()[i].quantity);
        EXPECT_EQ(ingredients[i].unit, porridge.ingredients()[i].unit);
    }
    EXPECT_EQ(recipes[1].id(), saladId);
    EXPECT_EQ(recipes[1].name(), salad.name());
    EXPECT_TRUE(recipes[1].instructions().empty());
    ASSERT_EQ(recipes[1].ingredients().size(), 1U);
    EXPECT_EQ(recipes[1].ingredients()[0].name, salad.ingredients()[0].name);

    const MealPlan plan = reopenedStorage.loadPlan();
    EXPECT_EQ(plan.recipeId(0, MealType::Breakfast), porridgeId);
    EXPECT_EQ(plan.recipeId(0, MealType::Lunch), 0);
    EXPECT_EQ(plan.recipeId(6, MealType::Dinner), saladId);
}

TEST(StorageTest, ReplacesAndClearsOnlyTheSelectedMeal) {
    Storage storage(QStringLiteral(":memory:"));
    const int firstId = storage.addRecipe(toast).id();
    const int secondId = storage.addRecipe(rice).id();

    storage.saveMeal(0, MealType::Breakfast, firstId);
    storage.saveMeal(0, MealType::Lunch, secondId);
    storage.saveMeal(1, MealType::Breakfast, firstId);
    EXPECT_EQ(storage.loadPlan().recipeId(0, MealType::Breakfast), firstId);

    storage.saveMeal(0, MealType::Breakfast, secondId);
    EXPECT_EQ(storage.loadPlan().recipeId(0, MealType::Breakfast), secondId);

    storage.saveMeal(0, MealType::Breakfast, 0);
    storage.saveMeal(0, MealType::Breakfast, 0);
    const MealPlan plan = storage.loadPlan();
    EXPECT_EQ(plan.recipeId(0, MealType::Breakfast), 0);
    EXPECT_EQ(plan.recipeId(0, MealType::Lunch), secondId);
    EXPECT_EQ(plan.recipeId(1, MealType::Breakfast), firstId);
    EXPECT_EQ(storage.loadRecipes().size(), 2U);
}

TEST(StorageTest, KeepsSeparateDatabasesIndependent) {
    Storage first(QStringLiteral(":memory:"));
    Storage second(QStringLiteral(":memory:"));
    const int toastId = first.addRecipe(toast).id();
    first.saveMeal(0, MealType::Breakfast, toastId);

    EXPECT_TRUE(second.loadRecipes().empty());
    EXPECT_EQ(second.loadPlan().recipeId(0, MealType::Breakfast), 0);

    const int riceId = second.addRecipe(rice).id();
    second.saveMeal(0, MealType::Lunch, riceId);

    const std::vector<Recipe> firstRecipes = first.loadRecipes();
    const std::vector<Recipe> secondRecipes = second.loadRecipes();
    ASSERT_EQ(firstRecipes.size(), 1U);
    ASSERT_EQ(secondRecipes.size(), 1U);
    EXPECT_EQ(firstRecipes[0].name(), "Toast");
    EXPECT_EQ(secondRecipes[0].name(), "Rice");
    EXPECT_EQ(first.loadPlan().recipeId(0, MealType::Lunch), 0);
    EXPECT_EQ(second.loadPlan().recipeId(0, MealType::Breakfast), 0);
}

TEST(StorageTest, RejectsInvalidMealArgumentsWithoutChangingPlan) {
    Storage storage(QStringLiteral(":memory:"));
    const int id = storage.addRecipe(toast).id();
    storage.saveMeal(0, MealType::Breakfast, id);
    storage.saveMeal(6, MealType::Dinner, id);

    EXPECT_THROW(storage.saveMeal(-1, MealType::Breakfast, 0), std::invalid_argument);
    EXPECT_THROW(storage.saveMeal(DaysPerWeek, MealType::Dinner, 0), std::invalid_argument);
    EXPECT_THROW(storage.saveMeal(0, static_cast<MealType>(MealsPerDay), 0), std::invalid_argument);
    EXPECT_THROW(storage.saveMeal(0, MealType::Breakfast, -1), std::invalid_argument);

    const MealPlan plan = storage.loadPlan();
    EXPECT_EQ(plan.recipeId(0, MealType::Breakfast), id);
    EXPECT_EQ(plan.recipeId(6, MealType::Dinner), id);
    EXPECT_EQ(storage.loadRecipes().size(), 1U);
}

TEST(StorageTest, RejectsUnknownRecipesWithoutChangingPlan) {
    Storage storage(QStringLiteral(":memory:"));
    const int id = storage.addRecipe(toast).id();
    storage.saveMeal(0, MealType::Breakfast, id);

    EXPECT_THROW(storage.saveMeal(0, MealType::Breakfast, id + 1), std::runtime_error);
    EXPECT_THROW(storage.saveMeal(0, MealType::Lunch, id + 1), std::runtime_error);

    const MealPlan plan = storage.loadPlan();
    EXPECT_EQ(plan.recipeId(0, MealType::Breakfast), id);
    EXPECT_EQ(plan.recipeId(0, MealType::Lunch), 0);
    EXPECT_EQ(storage.loadRecipes().size(), 1U);
}

TEST(StorageTest, RollsBackRecipeWhenSecondIngredientFails) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("recipes.sqlite"));
    Storage storage(path);

    ASSERT_TRUE(runSetupSql(path, {QStringLiteral(
        "CREATE TRIGGER reject_test_ingredient BEFORE INSERT ON ingredients "
        "WHEN NEW.name = 'Rejected ingredient' "
        "BEGIN SELECT RAISE(ABORT, 'Rejected test ingredient'); END")}));

    const Recipe rejected(0, "Rejected recipe", {
        {"Flour", 100.0, "g"},
        {"Rejected ingredient", 20.0, "g"},
    }, "Mix together.");
    EXPECT_THROW(storage.addRecipe(rejected), std::runtime_error);
    EXPECT_TRUE(storage.loadRecipes().empty());

    const Recipe saved = storage.addRecipe(toast);
    const std::vector<Recipe> recipes = storage.loadRecipes();
    ASSERT_EQ(recipes.size(), 1U);
    EXPECT_EQ(recipes[0].id(), saved.id());
    EXPECT_EQ(recipes[0].name(), toast.name());
    ASSERT_EQ(recipes[0].ingredients().size(), 1U);
    EXPECT_EQ(recipes[0].ingredients()[0].name, toast.ingredients()[0].name);
}

TEST(StorageTest, RollsBackRecipeWhenStatementCannotBePrepared) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("recipes.sqlite"));
    Storage storage(path);
    ASSERT_TRUE(runSetupSql(path, {QStringLiteral("ALTER TABLE ingredients RENAME TO old_ingredients")}));

    EXPECT_THROW(storage.addRecipe(toast), std::runtime_error);

    ASSERT_TRUE(runSetupSql(path, {QStringLiteral("ALTER TABLE old_ingredients RENAME TO ingredients")}));
    EXPECT_TRUE(storage.loadRecipes().empty());
    EXPECT_GT(storage.addRecipe(toast).id(), 0);
}

TEST(StorageTest, RollsBackRecipeWhenCommitFails) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("recipes.sqlite"));
    Storage storage(path);

    ASSERT_TRUE(runSetupSql(path, {
        QStringLiteral("CREATE TABLE deferred_links ("
                       "recipe_id INTEGER REFERENCES recipes(id) DEFERRABLE INITIALLY DEFERRED)"),
        QStringLiteral("CREATE TRIGGER create_invalid_link AFTER INSERT ON recipes "
                       "WHEN NEW.name = 'Rejected recipe' "
                       "BEGIN INSERT INTO deferred_links (recipe_id) VALUES (0); END"),
    }));

    const Recipe rejected(0, "Rejected recipe", toast.ingredients(), "");
    EXPECT_THROW(storage.addRecipe(rejected), std::runtime_error);
    EXPECT_TRUE(storage.loadRecipes().empty());

    const Recipe saved = storage.addRecipe(toast);
    const std::vector<Recipe> recipes = storage.loadRecipes();
    ASSERT_EQ(recipes.size(), 1U);
    EXPECT_EQ(recipes[0].id(), saved.id());
    EXPECT_EQ(recipes[0].name(), toast.name());
}

TEST(StorageTest, RejectsWriteWhenTransactionIsAlreadyOpen) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("recipes.sqlite"));
    Storage storage(path);

    QSqlDatabase database;
    for (const QString& name : QSqlDatabase::connectionNames()) {
        const QSqlDatabase candidate = QSqlDatabase::database(name, false);
        if (candidate.databaseName() == path) {
            database = candidate;
            break;
        }
    }
    ASSERT_TRUE(database.isOpen());
    ASSERT_TRUE(database.transaction()) << database.lastError().text().toStdString();

    EXPECT_THROW(storage.addRecipe(toast), std::runtime_error);
    EXPECT_TRUE(storage.loadRecipes().empty());

    ASSERT_TRUE(database.rollback()) << database.lastError().text().toStdString();
    EXPECT_GT(storage.addRecipe(toast).id(), 0);
}

TEST(StorageTest, RejectsPathInMissingDirectory) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("missing/recipes.sqlite"));

    EXPECT_THROW({ Storage storage(path); }, std::runtime_error);
    EXPECT_FALSE(QFile::exists(path));
}

TEST(StorageTest, RejectsAndPreservesCorruptDatabaseFile) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("corrupt.sqlite"));
    const QByteArray bytes(4096, 'x');
    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    ASSERT_EQ(file.write(bytes), bytes.size());
    file.close();

    EXPECT_THROW({ Storage storage(path); }, std::runtime_error);

    ASSERT_TRUE(file.open(QIODevice::ReadOnly));
    EXPECT_EQ(file.readAll(), bytes);
}

}
}
