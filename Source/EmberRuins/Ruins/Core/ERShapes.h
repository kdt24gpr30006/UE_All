// EmberRuins - 基本形状を組み合わせて作る簡易モデルの補助（コンストラクタ内で使う）

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace ERShapes
{
	enum class EShape : uint8 { Cube, Sphere, Cylinder, Cone };

	inline UStaticMesh* FindShape(EShape Shape)
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
		switch (Shape)
		{
		case EShape::Cube:		return Cube.Object;
		case EShape::Sphere:	return Sphere.Object;
		case EShape::Cylinder:	return Cylinder.Object;
		default:				return Cone.Object;
		}
	}

	inline UMaterialInterface* FindMaterial(const TCHAR* Path)
	{
		return LoadObject<UMaterialInterface>(nullptr, Path);
	}

	/** 発光マテリアル（M_ER_Glow）の色と強さを変えた動的インスタンスを、部品に設定する（BeginPlay 以降に呼ぶ） */
	inline void ApplyGlow(UStaticMeshComponent* Part, const FLinearColor& Color, float Intensity)
	{
		if (!Part)
		{
			return;
		}
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/EmberRuins/Materials/M_ER_Glow.M_ER_Glow"));
		if (UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Part))
		{
			Mid->SetVectorParameterValue(TEXT("Color"), Color);
			Mid->SetScalarParameterValue(TEXT("Intensity"), Intensity);
			Part->SetMaterial(0, Mid);
		}
	}

	/** Owner のコンストラクタ内で、Parent の下に形状を 1 つ足す（原点は中心、基本形は 100uu） */
	inline UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, EShape Shape,
		const FVector& Loc, const FRotator& Rot, const FVector& Scale, UMaterialInterface* Material)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(FindShape(Shape));
		Part->SetRelativeLocation(Loc);
		Part->SetRelativeRotation(Rot);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		if (Material)
		{
			Part->SetMaterial(0, Material);
		}
		return Part;
	}
}
