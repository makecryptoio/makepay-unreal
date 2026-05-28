#include "MakePayTypes.h"

namespace
{
    bool HasScheme(const FString& Url)
    {
        int32 SeparatorIndex = INDEX_NONE;
        return Url.FindChar(TEXT(':'), SeparatorIndex) && SeparatorIndex > 0;
    }

    bool IsHttpUrl(const FString& Url)
    {
        const FString Lower = Url.ToLower();
        return Lower.StartsWith(TEXT("http://")) || Lower.StartsWith(TEXT("https://"));
    }

    bool IsDeepLink(const FString& Url)
    {
        return HasScheme(Url) && !IsHttpUrl(Url) && !Url.Contains(TEXT(" "));
    }
}

bool FMakePayCheckoutSessionRequest::Validate(FString& OutError) const
{
    if (ExternalId.TrimStartAndEnd().IsEmpty())
    {
        OutError = TEXT("ExternalId is required.");
        return false;
    }

    if (AmountMinor <= 0)
    {
        OutError = TEXT("AmountMinor must be greater than zero.");
        return false;
    }

    if (Currency.TrimStartAndEnd().IsEmpty())
    {
        OutError = TEXT("Currency is required.");
        return false;
    }

    if (!SuccessUrl.IsEmpty() && !IsHttpUrl(SuccessUrl) && !IsDeepLink(SuccessUrl))
    {
        OutError = TEXT("SuccessUrl must be an HTTP(S) URL or a deep link.");
        return false;
    }

    if (!CancelUrl.IsEmpty() && !IsHttpUrl(CancelUrl) && !IsDeepLink(CancelUrl))
    {
        OutError = TEXT("CancelUrl must be an HTTP(S) URL or a deep link.");
        return false;
    }

    OutError.Empty();
    return true;
}

bool FMakePayCheckoutSessionResponse::IsValid() const
{
    return !CheckoutUrl.TrimStartAndEnd().IsEmpty();
}

FMakePayCheckoutError FMakePayCheckoutError::Validation(const FString& Message)
{
    FMakePayCheckoutError Error;
    Error.StatusCode = -1;
    Error.Message = Message;
    return Error;
}

FMakePayCheckoutError FMakePayCheckoutError::RequestFailed(int32 StatusCode, const FString& Message, const FString& ResponseBody)
{
    FMakePayCheckoutError Error;
    Error.StatusCode = StatusCode;
    Error.Message = Message.IsEmpty() ? TEXT("Checkout request failed.") : Message;
    Error.ResponseBody = ResponseBody;
    return Error;
}

bool FMakePayCheckoutResult::IsPaid() const
{
    return Status == EMakePayCheckoutResultStatus::Paid;
}
