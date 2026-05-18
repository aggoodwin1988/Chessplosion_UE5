// Fill out your copyright notice in the Description page of Project Settings.


#include "AChessPieceActor.h"

// Sets default values
AAChessPieceActor::AAChessPieceActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AAChessPieceActor::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AAChessPieceActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

