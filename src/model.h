#pragma once

#include <array>
#include <string>
#include <vector>

namespace meals {

struct Ingredient {
    std::string name;
    double quantity;
    std::string unit;
};

class Recipe {
public:
    Recipe(int id, const std::string& name, const std::vector<Ingredient>& ingredients,
           const std::string& instructions);

    int id() const;
    const std::string& name() const;
    const std::vector<Ingredient>& ingredients() const;
    const std::string& instructions() const;

private:
    int id_;
    std::string name_;
    std::vector<Ingredient> ingredients_;
    std::string instructions_;
};

const Recipe* findRecipe(const std::vector<Recipe>& recipes, int id);

enum class MealType { Breakfast, Lunch, Dinner };

constexpr int DaysPerWeek = 7;
constexpr int MealsPerDay = 3;

const char* dayName(int day);
const char* mealName(MealType meal);

class MealPlan {
public:
    int recipeId(int day, MealType meal) const;
    void setRecipe(int day, MealType meal, int recipeId);

private:
    // A zero recipe ID represents an empty meal.
    std::array<std::array<int, MealsPerDay>, DaysPerWeek> recipes_{};
};

struct MenuEntry {
    int day;
    MealType meal;
    int recipeId;
};

class MenuView {
public:
    virtual ~MenuView() = default;
    virtual std::vector<MenuEntry> entries(const MealPlan& plan, int day) const = 0;
};

class DayMenuView : public MenuView {
public:
    std::vector<MenuEntry> entries(const MealPlan& plan, int day) const override;
};

class WeekMenuView : public MenuView {
public:
    std::vector<MenuEntry> entries(const MealPlan& plan, int day) const override;
};

}
