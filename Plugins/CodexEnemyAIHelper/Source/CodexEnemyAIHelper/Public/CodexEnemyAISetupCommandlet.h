#pragma once

#include "Commandlets/Commandlet.h"
#include "CodexEnemyAISetupCommandlet.generated.h"

UCLASS()
class UCodexEnemyAISetupCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UCodexEnemyAISetupCommandlet();

	virtual int32 Main(const FString& Params) override;
};
