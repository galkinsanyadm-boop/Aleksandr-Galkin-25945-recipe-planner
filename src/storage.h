#pragma once

#include "model.h"

#include <QSqlDatabase>
#include <QString>

namespace meals {

class Storage {
public:
    explicit Storage(const QString& path);
    ~Storage();

    Storage(const Storage&) = delete;
    Storage& operator=(const Storage&) = delete;

    std::vector<Recipe> loadRecipes() const;
    MealPlan loadPlan() const;
    Recipe addRecipe(const Recipe& draft);
    void saveMeal(int day, MealType type, int id);

private:
    std::vector<Ingredient> loadIngredients(int recipeId) const;
    void close();

    QString connectionName_;
    QSqlDatabase database_;
};

}
