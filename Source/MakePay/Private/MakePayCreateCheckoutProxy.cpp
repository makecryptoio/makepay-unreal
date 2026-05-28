#include "MakePayCreateCheckoutProxy.h"

#include "Dom/JsonObject.h"
#include "HttpModule.h"
#include "MakePayBlueprintLibrary.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

UMakePayCreateCheckoutProxy* UMakePayCreateCheckoutProxy::CreateCheckoutSession(
    UObject* WorldContextObject,
    const FString& BackendEndpointUrl,
    const FMakePayCheckoutSessionRequest& CheckoutRequest,
    float TimeoutSeconds)
{
    UMakePayCreateCheckoutProxy* Proxy = NewObject<UMakePayCreateCheckoutProxy>();
    Proxy->WorldContextObject = WorldContextObject;
    Proxy->BackendEndpointUrl = BackendEndpointUrl;
    Proxy->CheckoutRequest = CheckoutRequest;
    Proxy->TimeoutSeconds = TimeoutSeconds;
    if (WorldContextObject != nullptr)
    {
        Proxy->RegisterWithGameInstance(WorldContextObject);
    }
    return Proxy;
}

void UMakePayCreateCheckoutProxy::Activate()
{
    if (!UMakePayBlueprintLibrary::IsHttpUrl(BackendEndpointUrl))
    {
        Fail(TEXT("Backend endpoint must be an absolute HTTP or HTTPS URL."));
        return;
    }

    FString ValidationError;
    if (!CheckoutRequest.Validate(ValidationError))
    {
        Fail(ValidationError, -1);
        return;
    }

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> HttpRequest = FHttpModule::Get().CreateRequest();
    HttpRequest->SetURL(BackendEndpointUrl);
    HttpRequest->SetVerb(TEXT("POST"));
    HttpRequest->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    HttpRequest->SetHeader(TEXT("Accept"), TEXT("application/json"));
    HttpRequest->SetContentAsString(SerializeRequest(CheckoutRequest));
    HttpRequest->SetTimeout(FMath::Max(1.0f, TimeoutSeconds));
    HttpRequest->OnProcessRequestComplete().BindUObject(this, &UMakePayCreateCheckoutProxy::HandleResponse);

    if (!HttpRequest->ProcessRequest())
    {
        Fail(TEXT("Unable to start checkout request."));
    }
}

void UMakePayCreateCheckoutProxy::HandleResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{
    if (!bWasSuccessful || !Response.IsValid())
    {
        Fail(TEXT("Checkout request failed before a response was received."));
        return;
    }

    const int32 StatusCode = Response->GetResponseCode();
    const FString Body = Response->GetContentAsString();
    if (StatusCode < 200 || StatusCode >= 300)
    {
        Fail(FString::Printf(TEXT("Checkout request returned HTTP %d."), StatusCode), StatusCode, Body);
        return;
    }

    FMakePayCheckoutSessionResponse CheckoutResponse;
    FString ParseError;
    if (!ParseResponse(Body, CheckoutResponse, ParseError))
    {
        Fail(ParseError, StatusCode, Body);
        return;
    }

    OnSuccess.Broadcast(CheckoutResponse);
    SetReadyToDestroy();
}

void UMakePayCreateCheckoutProxy::Fail(const FString& Message, int32 StatusCode, const FString& ResponseBody)
{
    OnFailure.Broadcast(FMakePayCheckoutError::RequestFailed(StatusCode, Message, ResponseBody));
    SetReadyToDestroy();
}

FString UMakePayCreateCheckoutProxy::SerializeRequest(const FMakePayCheckoutSessionRequest& Request)
{
    TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
    Json->SetStringField(TEXT("externalId"), Request.ExternalId);
    Json->SetNumberField(TEXT("amountMinor"), static_cast<double>(Request.AmountMinor));
    Json->SetStringField(TEXT("currency"), Request.Currency);

    if (!Request.Description.IsEmpty())
    {
        Json->SetStringField(TEXT("description"), Request.Description);
    }

    if (!Request.CustomerEmail.IsEmpty())
    {
        Json->SetStringField(TEXT("customerEmail"), Request.CustomerEmail);
    }

    if (!Request.SuccessUrl.IsEmpty())
    {
        Json->SetStringField(TEXT("successUrl"), Request.SuccessUrl);
    }

    if (!Request.CancelUrl.IsEmpty())
    {
        Json->SetStringField(TEXT("cancelUrl"), Request.CancelUrl);
    }

    if (!Request.MetadataJson.IsEmpty())
    {
        Json->SetStringField(TEXT("metadataJson"), Request.MetadataJson);
    }

    FString Output;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
    FJsonSerializer::Serialize(Json, Writer);
    return Output;
}

bool UMakePayCreateCheckoutProxy::ParseResponse(const FString& Body, FMakePayCheckoutSessionResponse& OutResponse, FString& OutError)
{
    TSharedPtr<FJsonObject> Json;
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Body);
    if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
    {
        OutError = TEXT("Backend returned invalid JSON.");
        return false;
    }

    Json->TryGetStringField(TEXT("checkoutUrl"), OutResponse.CheckoutUrl);
    Json->TryGetStringField(TEXT("sessionId"), OutResponse.SessionId);
    Json->TryGetStringField(TEXT("paymentId"), OutResponse.PaymentId);
    Json->TryGetStringField(TEXT("externalId"), OutResponse.ExternalId);
    Json->TryGetStringField(TEXT("expiresAt"), OutResponse.ExpiresAt);

    if (!OutResponse.IsValid())
    {
        OutError = TEXT("Backend response must include checkoutUrl.");
        return false;
    }

    OutError.Empty();
    return true;
}
