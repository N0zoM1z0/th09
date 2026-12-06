#include "RuntimePolarMath.hpp"
#include "EnemyEclExInstructions.hpp"
#include "AsciiManager.hpp"
#include "EnemyManager.hpp"
#include "ExAttackController.hpp"
#include <stddef.h>
#include "GameManagerRuntimeView.hpp"

typedef char EnemyExAttackMoreNativeContextFields[
    (offsetof(EnemyView, activeContext) == 0x2CE0 &&
     offsetof(Th09EclContextView, floatVariables3C) == 0x3C &&
     offsetof(Th09EclContextView, floatVariables6C) == 0x6C &&
     offsetof(EnemyView, position) == 0x2D74 &&
     offsetof(EnemyView, manager) == 0x00) ? 1 : -1];


void __fastcall EnemyEclExInstruction6(
    EnemyView *enemy, EnemyEclExInstructionView *)
{

    Float3 position;
    position.x = enemy->activeContext->floatVariables6C[0];
    position.y = enemy->activeContext->floatVariables6C[1];
    position.z = 0.0f;
    g_GameManager.exAttackController->Spawn(
        10, &position,
        1 - enemy->manager->sideIndex, 0);
}

void __fastcall EnemyEclExInstruction7(
    EnemyView *enemy, EnemyEclExInstructionView *)
{

    Float3 position;
    position.x = enemy->activeContext->floatVariables6C[0];
    position.y = enemy->activeContext->floatVariables6C[1];
    position.z = enemy->activeContext->floatVariables3C[0];
    g_GameManager.exAttackController->Spawn(
        11, &position,
        1 - enemy->manager->sideIndex, 0);
}

void __fastcall EnemyEclExInstruction8(
    EnemyView *enemy, EnemyEclExInstructionView *)
{

    Float3 position;
    position.x = enemy->activeContext->floatVariables6C[0];
    position.y = enemy->activeContext->floatVariables6C[1];
    position.z = enemy->activeContext->floatVariables3C[0];
    g_GameManager.exAttackController->Spawn(
        12, &position,
        1 - enemy->manager->sideIndex, 0);
}

void __fastcall EnemyEclExInstruction9(
    EnemyView *enemy, EnemyEclExInstructionView *)
{

    Float3 parameter;

    SetPolar2D(reinterpret_cast<Float2 *>(&(parameter)), 1.5707964f, 64.0f);
    parameter += reinterpret_cast<const Float3 &>(enemy->position);
    parameter.z = 1.5707964f;
    g_GameManager.exAttackController->Spawn(
        22, reinterpret_cast<const Float3 *>(&enemy->position), 1 - enemy->manager->sideIndex,
        reinterpret_cast<int>(&parameter));

    SetPolar2D(reinterpret_cast<Float2 *>(&(parameter)), 1.2566371f, 64.0f);
    parameter += reinterpret_cast<const Float3 &>(enemy->position);
    parameter.z = 1.2566371f;
    g_GameManager.exAttackController->Spawn(
        22, reinterpret_cast<const Float3 *>(&enemy->position), 1 - enemy->manager->sideIndex,
        reinterpret_cast<int>(&parameter));

    SetPolar2D(reinterpret_cast<Float2 *>(&(parameter)), 1.8849556f, 64.0f);
    parameter += reinterpret_cast<const Float3 &>(enemy->position);
    parameter.z = 1.8849556f;
    g_GameManager.exAttackController->Spawn(
        22, reinterpret_cast<const Float3 *>(&enemy->position), 1 - enemy->manager->sideIndex,
        reinterpret_cast<int>(&parameter));
}
