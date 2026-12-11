#include "storage.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

#include <stdexcept>

namespace meals {
namespace {

QSqlQuery queryDatabase(const QSqlDatabase& database, const QString& sql)
{
    QSqlQuery query(database);
    if (!query.exec(sql)) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }
    return query;
}

void prepare(QSqlQuery& query, const QString& sql)
{
    if (!query.prepare(sql)) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }
}

void execute(QSqlQuery& query)
{
    if (!query.exec()) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }
}

}

Storage::Storage(const QString& path)
    : connectionName_(QUuid::createUuid().toString()),
      database_(QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName_))
{
    try {
        database_.setDatabaseName(path);
        if (!database_.open()) {
            throw std::runtime_error(database_.lastError().text().toStdString());
        }

        queryDatabase(database_, QStringLiteral("PRAGMA foreign_keys = ON"));
        queryDatabase(database_, QStringLiteral(
            "CREATE TABLE IF NOT EXISTS recipes ("
            "id INTEGER PRIMARY KEY CHECK (id BETWEEN 1 AND 2147483647), "
            "name TEXT NOT NULL, instructions TEXT NOT NULL)"));
        queryDatabase(database_, QStringLiteral(
            "CREATE TABLE IF NOT EXISTS ingredients ("
            "recipe_id INTEGER NOT NULL REFERENCES recipes(id), "
            "position INTEGER NOT NULL, name TEXT NOT NULL, "
            "quantity REAL NOT NULL CHECK (quantity > 0), unit TEXT NOT NULL, "
            "PRIMARY KEY (recipe_id, position))"));
        queryDatabase(database_, QStringLiteral(
            "CREATE TABLE IF NOT EXISTS meal_plan ("
            "day INTEGER NOT NULL CHECK (day BETWEEN 0 AND 6), "
            "meal INTEGER NOT NULL CHECK (meal BETWEEN 0 AND 2), "
            "recipe_id INTEGER NOT NULL REFERENCES recipes(id), "
            "PRIMARY KEY (day, meal))"));
    } catch (...) {
        close();
        throw;
    }
}

Storage::~Storage()
{
    close();
}

void Storage::close()
{
    database_.close();
    // Qt needs all handles released before removing a connection.
    database_ = QSqlDatabase();
    QSqlDatabase::removeDatabase(connectionName_);
}

std::vector<Recipe> Storage::loadRecipes() const
{
    QSqlQuery query = queryDatabase(database_, QStringLiteral(
        "SELECT id, name, instructions FROM recipes ORDER BY id"));
    std::vector<Recipe> recipes;
    while (query.next()) {
        const int id = query.value(0).toInt();
        recipes.emplace_back(id, query.value(1).toString().toStdString(),
                             loadIngredients(id), query.value(2).toString().toStdString());
    }
    return recipes;
}

std::vector<Ingredient> Storage::loadIngredients(int recipeId) const
{
    QSqlQuery query(database_);
    prepare(query, QStringLiteral(
        "SELECT name, quantity, unit FROM ingredients WHERE recipe_id = ? ORDER BY position"));
    query.addBindValue(recipeId);
    execute(query);

    std::vector<Ingredient> ingredients;
    while (query.next()) {
        ingredients.push_back({query.value(0).toString().toStdString(),
                               query.value(1).toDouble(),
                               query.value(2).toString().toStdString()});
    }
    return ingredients;
}

MealPlan Storage::loadPlan() const
{
    QSqlQuery query = queryDatabase(database_, QStringLiteral(
        "SELECT day, meal, recipe_id FROM meal_plan"));
    MealPlan plan;
    while (query.next()) {
        plan.setRecipe(query.value(0).toInt(), static_cast<MealType>(query.value(1).toInt()),
                       query.value(2).toInt());
    }
    return plan;
}

Recipe Storage::addRecipe(const Recipe& draft)
{
    if (!database_.transaction()) {
        throw std::runtime_error(database_.lastError().text().toStdString());
    }
    try {
        QSqlQuery recipe(database_);
        prepare(recipe, QStringLiteral("INSERT INTO recipes (name, instructions) VALUES (?, ?)"));
        recipe.addBindValue(QString::fromStdString(draft.name()));
        recipe.addBindValue(QString::fromStdString(draft.instructions()));
        execute(recipe);
        const int id = recipe.lastInsertId().toInt();

        QSqlQuery ingredient(database_);
        prepare(ingredient, QStringLiteral(
            "INSERT INTO ingredients (recipe_id, position, name, quantity, unit) VALUES (?, ?, ?, ?, ?)"));
        int position = 0;
        for (const Ingredient& item : draft.ingredients()) {
            ingredient.bindValue(0, id);
            ingredient.bindValue(1, position++);
            ingredient.bindValue(2, QString::fromStdString(item.name));
            ingredient.bindValue(3, item.quantity);
            ingredient.bindValue(4, QString::fromStdString(item.unit));
            execute(ingredient);
        }

        Recipe saved(id, draft.name(), draft.ingredients(), draft.instructions());
        if (!database_.commit()) {
            throw std::runtime_error(database_.lastError().text().toStdString());
        }
        return saved;
    } catch (...) {
        database_.rollback();
        throw;
    }
}

void Storage::saveMeal(int day, MealType type, int id)
{
    dayName(day);
    mealName(type);
    if (id < 0) {
        throw std::invalid_argument("Номер рецепта не может быть отрицательным");
    }

    QSqlQuery query(database_);
    if (id == 0) {
        prepare(query, QStringLiteral("DELETE FROM meal_plan WHERE day = ? AND meal = ?"));
    } else {
        prepare(query, QStringLiteral(
            "INSERT INTO meal_plan (day, meal, recipe_id) VALUES (?, ?, ?) "
            "ON CONFLICT (day, meal) DO UPDATE SET recipe_id = excluded.recipe_id"));
        query.bindValue(2, id);
    }
    query.bindValue(0, day);
    query.bindValue(1, static_cast<int>(type));
    execute(query);
}

}
