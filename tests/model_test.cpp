#include "model.h"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

using namespace meals;

namespace {

const std::vector<Ingredient> ingredients = {{"Овсянка", 100, "г"}, {"Молоко", 0.5, "л"}};

TEST(RecipeTest, StoresRecipeFieldsAndIngredientOrder) {
    Recipe recipe(7, "Каша с молоком", ingredients, "Сварить овсянку.");

    EXPECT_EQ(recipe.id(), 7);
    EXPECT_EQ(recipe.name(), "Каша с молоком");
    EXPECT_EQ(recipe.instructions(), "Сварить овсянку.");
    ASSERT_EQ(recipe.ingredients().size(), 2u);
    EXPECT_EQ(recipe.ingredients()[0].name, "Овсянка");
    EXPECT_DOUBLE_EQ(recipe.ingredients()[0].quantity, 100);
    EXPECT_EQ(recipe.ingredients()[0].unit, "г");
    EXPECT_EQ(recipe.ingredients()[1].name, "Молоко");
    EXPECT_DOUBLE_EQ(recipe.ingredients()[1].quantity, 0.5);
    EXPECT_EQ(recipe.ingredients()[1].unit, "л");
}

TEST(RecipeTest, AllowsDraftAndEmptyInstructions) {
    Recipe recipe(0, "Каша", ingredients, "");

    EXPECT_EQ(recipe.id(), 0);
    EXPECT_TRUE(recipe.instructions().empty());
}

TEST(RecipeTest, RejectsInvalidRecipeFields) {
    EXPECT_THROW(Recipe(-1, "Каша", ingredients, ""), std::invalid_argument);
    EXPECT_THROW(Recipe(0, "", ingredients, ""), std::invalid_argument);
    EXPECT_THROW(Recipe(0, " \t", ingredients, ""), std::invalid_argument);
    EXPECT_THROW(Recipe(0, "Каша", {}, ""), std::invalid_argument);
}

TEST(RecipeTest, RejectsInvalidIngredientFields) {
    EXPECT_THROW(Recipe(0, "Каша", {{"", 20, "г"}}, ""), std::invalid_argument);
    EXPECT_THROW(Recipe(0, "Каша", {{" \t", 20, "г"}}, ""), std::invalid_argument);
    EXPECT_THROW(Recipe(0, "Каша", {{"Овсянка", 20, ""}}, ""), std::invalid_argument);
    EXPECT_THROW(Recipe(0, "Каша", {{"Овсянка", 20, " \t"}}, ""), std::invalid_argument);
    EXPECT_THROW(Recipe(0, "Каша", {{"Овсянка", 0, "г"}}, ""), std::invalid_argument);
    EXPECT_THROW(Recipe(0, "Каша", {{"Овсянка", -1, "г"}}, ""), std::invalid_argument);

    double infinite = std::numeric_limits<double>::infinity();
    double notANumber = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(Recipe(0, "Каша", {{"Овсянка", infinite, "г"}}, ""), std::invalid_argument);
    EXPECT_THROW(Recipe(0, "Каша", {{"Овсянка", notANumber, "г"}}, ""), std::invalid_argument);
}

TEST(RecipeTest, FindsRecipeById) {
    std::vector<Recipe> recipes = {
        Recipe(4, "Каша", ingredients, ""),
        Recipe(8, "Другая каша", ingredients, "")
    };

    EXPECT_EQ(findRecipe(recipes, 8), &recipes[1]);
    EXPECT_EQ(findRecipe(recipes, 9), nullptr);
    EXPECT_EQ(findRecipe({}, 8), nullptr);
}

TEST(MealPlanTest, NamesDaysAndMeals) {
    EXPECT_STREQ(dayName(0), "Понедельник");
    EXPECT_STREQ(dayName(6), "Воскресенье");
    EXPECT_STREQ(mealName(MealType::Breakfast), "Завтрак");
    EXPECT_STREQ(mealName(MealType::Lunch), "Обед");
    EXPECT_STREQ(mealName(MealType::Dinner), "Ужин");

    EXPECT_THROW(dayName(-1), std::invalid_argument);
    EXPECT_THROW(dayName(DaysPerWeek), std::invalid_argument);
    EXPECT_THROW(mealName(static_cast<MealType>(-1)), std::invalid_argument);
    EXPECT_THROW(mealName(static_cast<MealType>(MealsPerDay)), std::invalid_argument);
}

TEST(MealPlanTest, SetsReplacesAndClearsRecipe) {
    MealPlan plan;

    EXPECT_EQ(plan.recipeId(0, MealType::Breakfast), 0);
    plan.setRecipe(0, MealType::Breakfast, 4);
    plan.setRecipe(6, MealType::Dinner, 2);
    EXPECT_EQ(plan.recipeId(0, MealType::Breakfast), 4);
    EXPECT_EQ(plan.recipeId(6, MealType::Dinner), 2);
    EXPECT_EQ(plan.recipeId(0, MealType::Lunch), 0);

    plan.setRecipe(0, MealType::Breakfast, 8);
    EXPECT_EQ(plan.recipeId(0, MealType::Breakfast), 8);
    plan.setRecipe(0, MealType::Breakfast, 0);
    EXPECT_EQ(plan.recipeId(0, MealType::Breakfast), 0);
    EXPECT_EQ(plan.recipeId(6, MealType::Dinner), 2);
}

TEST(MealPlanTest, RejectsInvalidDayMealAndRecipeId) {
    MealPlan plan;
    MealType unknown = static_cast<MealType>(MealsPerDay);

    EXPECT_THROW(plan.recipeId(-1, MealType::Lunch), std::invalid_argument);
    EXPECT_THROW(plan.recipeId(0, unknown), std::invalid_argument);
    EXPECT_THROW(plan.setRecipe(DaysPerWeek, MealType::Breakfast, 1), std::invalid_argument);
    EXPECT_THROW(plan.setRecipe(0, unknown, 1), std::invalid_argument);
    EXPECT_THROW(plan.setRecipe(0, MealType::Breakfast, -1), std::invalid_argument);
}

TEST(MenuViewTest, ShowsAllThreeMealsOfSelectedDay) {
    MealPlan plan;
    plan.setRecipe(4, MealType::Lunch, 8);
    plan.setRecipe(5, MealType::Breakfast, 4);
    DayMenuView dayView;
    const MenuView& view = dayView;

    std::vector<MenuEntry> entries = view.entries(plan, 4);

    ASSERT_EQ(entries.size(), 3u);
    EXPECT_EQ(entries[0].day, 4);
    EXPECT_EQ(entries[0].meal, MealType::Breakfast);
    EXPECT_EQ(entries[0].recipeId, 0);
    EXPECT_EQ(entries[1].day, 4);
    EXPECT_EQ(entries[1].meal, MealType::Lunch);
    EXPECT_EQ(entries[1].recipeId, 8);
    EXPECT_EQ(entries[2].day, 4);
    EXPECT_EQ(entries[2].meal, MealType::Dinner);
    EXPECT_EQ(entries[2].recipeId, 0);
    EXPECT_THROW(view.entries(plan, DaysPerWeek), std::invalid_argument);
}

TEST(MenuViewTest, ShowsAllDaysInOrderWithoutUsingSelectedDay) {
    MealPlan plan;
    plan.setRecipe(0, MealType::Breakfast, 4);
    plan.setRecipe(6, MealType::Dinner, 8);
    WeekMenuView weekView;
    const MenuView& view = weekView;

    std::vector<MenuEntry> entries = view.entries(plan, -1);

    ASSERT_EQ(entries.size(), 21u);
    for (int day = 0; day < DaysPerWeek; ++day) {
        for (int index = 0; index < MealsPerDay; ++index) {
            const MenuEntry& entry = entries[day * MealsPerDay + index];
            EXPECT_EQ(entry.day, day);
            EXPECT_EQ(entry.meal, static_cast<MealType>(index));
        }
    }
    EXPECT_EQ(entries.front().recipeId, 4);
    EXPECT_EQ(entries[1].recipeId, 0);
    EXPECT_EQ(entries.back().recipeId, 8);
}

}
