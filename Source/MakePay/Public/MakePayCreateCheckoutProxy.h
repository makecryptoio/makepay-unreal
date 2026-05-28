#pragma once

#include "CoreMinimal.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "MakePayTypes.h"
#include "MakePayCreateCheckoutProxy.generated.h"

UCLASS()
class MAKEPAY_API UMakePayCreateCheckoutProxy : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable)
    FMakePayCheckoutSessionSuccess OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FMakePayCheckoutSessionFailure OnFailure;

    UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true", WorldContext = "WorldContextObject", DisplayName = "Create MakePay Checkout Session"), Category = "MakePay|Checkout")
    static UMakePayCreateCheckoutProxy* CreateCheckoutSession(
        UObject* WorldContextObject,
        const FString& BackendEndpointUrl,
        const FMakePayCheckoutSessionRequest& CheckoutRequest,
        float TimeoutSeconds);

    virtual void Activate() override;

private:
    UPROPERTY()
    UObject* WorldContextObject = nullptr;

    FString BackendEndpointUrl;
    FMakePayCheckoutSessionRequest CheckoutRequest;
    float TimeoutSeconds = 20.0f;

    void HandleResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);
    void Fail(const FString& Message, int32 StatusCode = 0, const FString& ResponseBody = FString());

    static FString SerializeRequest(const FMakePayCheckoutSessionRequest& Request);
    static bool ParseResponse(const FString& Body, FMakePayCheckoutSessionResponse& OutResponse, FString& OutError);
};
