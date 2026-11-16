// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Core/ChessTypes.h"


/**
 * 
 */
class CHESSPLOSION_API FChessCombatResolver final
{
public:

	static bool ResolveDirectAttack(const FChessPosition& Position, const FChessMove& Move, FCombatResult& OutResult);

private:
	
	FChessCombatResolver() = delete;

};
