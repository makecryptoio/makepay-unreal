#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MakePayTypes.h"
#include "MakePayBlueprintLibrary.generated.h"

UCLASS()
class MAKEPAY_API UMakePayBlueprintLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category = "MakePay|Checkout")
    static FString BuildReturnUrl(const FString& Scheme, const FString& Path, const FString& ExternalId);

    UFUNCTION(BlueprintPure, Category = "MakePay|Checkout")
    static bool IsHttpUrl(const FString& Url);

    UFUNCTION(BlueprintPure, Category = "MakePay|Checkout")
    static bool IsTrustedMakePayCheckoutUrl(const FString& CheckoutUrl);

    UFUNCTION(BlueprintCallable, Category = "MakePay|Checkout")
    static bool OpenCheckoutUrl(const FString& CheckoutUrl, bool bRequireTrustedMakePayHost, UPARAM(ref) FString& ErrorMessage);

    UFUNCTION(BlueprintPure, Category = "MakePay|Checkout")
    static bool ParseCheckoutReturnUrl(const FString& Url, UPARAM(ref) FMakePayCheckoutResult& Result);
};
