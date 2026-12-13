#pragma once

#include "model.h"

#include <QSqlDatabase>
#include <QString>

/// @file
/// @brief Saving and loading recipes and meal assignments.

namespace meals {

/// @brief Keeps recipes and the weekly meal plan in SQLite.
class Storage {
public:
    /// @brief Opens the database and creates any missing tables.
    /// @param path SQLite file path, or :memory: for a temporary database.
    /// @throws std::runtime_error If SQLite cannot open or initialize the database.
    explicit Storage(const QString& path);

    /// @brief Closes the connection and removes it from Qt's connection list.
    ~Storage();

    Storage(const Storage&) = delete;
    Storage& operator=(const Storage&) = delete;

    /// @return Saved recipes in ID order, with their ingredients.
    std::vector<Recipe> loadRecipes() const;

    /// @return The weekly plan with the saved recipes assigned to meals.
    MealPlan loadPlan() const;

    /// @brief Saves a recipe and its ingredients in one transaction.
    /// @param draft Recipe to save.
    /// @return The recipe with the ID assigned by SQLite.
    /// @throws std::runtime_error If SQLite cannot save the recipe.
    Recipe addRecipe(const Recipe& draft);

    /// @brief Saves or clears a meal assignment.
    /// @param day Day index, with Monday at zero.
    /// @param type Meal slot to change.
    /// @param id Saved recipe ID. Use zero to clear the slot.
    /// @throws std::invalid_argument If the day or meal is invalid or the ID is negative.
    /// @throws std::runtime_error If SQLite rejects the change.
    void saveMeal(int day, MealType type, int id);

private:
    std::vector<Ingredient> loadIngredients(int recipeId) const;
    void close();

    QString connectionName_;
    QSqlDatabase database_;
};

}
