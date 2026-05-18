// Fill out your copyright notice in the Description page of Project Settings.


#include "Board/ABoardManager.h"

// Sets default values
AABoardManager::AABoardManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AABoardManager::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AABoardManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

