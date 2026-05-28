#include "MakePayBlueprintLibrary.h"

#include "GenericPlatform/GenericPlatformHttp.h"
#include "HAL/PlatformProcess.h"

namespace
{
    FString NormalizeScheme(const FString& Scheme)
    {
        FString Normalized = Scheme.TrimStartAndEnd();
        const int32 Separator = Normalized.Find(TEXT("://"), ESearchCase::CaseSensitive);
        if (Separator >= 0)
        {
            Normalized = Normalized.Left(Separator);
        }

        FString Clean;
        for (int32 Index = 0; Index < Normalized.Len(); ++Index)
        {
            const TCHAR Character = Normalized[Index];
            if (FChar::IsAlnum(Character) || Character == TEXT('+') || Character == TEXT('-') || Character == TEXT('.'))
            {
                Clean.AppendChar(Character);
            }
        }

        return Clean;
    }

    FString NormalizePath(const FString& Path)
    {
        FString Normalized = Path.TrimStartAndEnd();
        while (Normalized.StartsWith(TEXT("/")))
        {
            Normalized = Normalized.RightChop(1);
        }

        return Normalized.IsEmpty() ? TEXT("makepay/return") : Normalized;
    }

    FString ExtractHost(const FString& Url)
    {
        const FString WithoutScheme = Url.Mid(8);
        int32 HostEnd = WithoutScheme.Len();

        for (const TCHAR Separator : { TEXT('/'), TEXT('?'), TEXT('#') })
        {
            int32 Found = INDEX_NONE;
            if (WithoutScheme.FindChar(Separator, Found) && Found >= 0)
            {
                HostEnd = FMath::Min(HostEnd, Found);
            }
        }

        return WithoutScheme.Left(HostEnd).ToLower();
    }

    void AddQueryPairs(TMap<FString, FString>& Values, FString Segment)
    {
        Segment.TrimStartAndEndInline();
        Segment.RemoveFromStart(TEXT("?"));
        Segment.RemoveFromStart(TEXT("#"));

        int32 QuestionIndex = INDEX_NONE;
        if (Segment.FindChar(TEXT('?'), QuestionIndex))
        {
            Segment = Segment.Mid(QuestionIndex + 1);
        }

        int32 HashIndex = INDEX_NONE;
        if (Segment.FindChar(TEXT('#'), HashIndex))
        {
            Segment = Segment.Left(HashIndex);
        }

        TArray<FString> Pairs;
        Segment.ParseIntoArray(Pairs, TEXT("&"), true);
        for (const FString& Pair : Pairs)
        {
            FString Key;
            FString Value;
            if (!Pair.Split(TEXT("="), &Key, &Value))
            {
                Key = Pair;
                Value.Empty();
            }

            Key = FGenericPlatformHttp::UrlDecode(Key);
            if (!Key.IsEmpty())
            {
                Values.Add(Key, FGenericPlatformHttp::UrlDecode(Value));
            }
        }
    }

    FString GetValue(const TMap<FString, FString>& Values, std::initializer_list<const TCHAR*> Keys)
    {
        for (const TCHAR* Key : Keys)
        {
            const FString* Value = Values.Find(Key);
            if (Value != nullptr && !Value->IsEmpty())
            {
                return *Value;
            }
        }

        return FString();
    }

    EMakePayCheckoutResultStatus ParseStatus(const FString& Status)
    {
        const FString Normalized = Status.TrimStartAndEnd().ToLower();
        if (Normalized == TEXT("paid") || Normalized == TEXT("succeeded") || Normalized == TEXT("success") || Normalized == TEXT("complete") || Normalized == TEXT("completed"))
        {
            return EMakePayCheckoutResultStatus::Paid;
        }

        if (Normalized == TEXT("pending") || Normalized == TEXT("processing") || Normalized == TEXT("open"))
        {
            return EMakePayCheckoutResultStatus::Pending;
        }

        if (Normalized == TEXT("failed") || Normalized == TEXT("expired") || Normalized == TEXT("error"))
        {
            return EMakePayCheckoutResultStatus::Failed;
        }

        if (Normalized == TEXT("canceled") || Normalized == TEXT("cancelled") || Normalized == TEXT("cancel"))
        {
            return EMakePayCheckoutResultStatus::Canceled;
        }

        return EMakePayCheckoutResultStatus::Unknown;
    }
}

FString UMakePayBlueprintLibrary::BuildReturnUrl(const FString& Scheme, const FString& Path, const FString& ExternalId)
{
    const FString NormalizedScheme = NormalizeScheme(Scheme);
    const FString NormalizedPath = NormalizePath(Path);
    FString Url = FString::Printf(TEXT("%s://%s"), *NormalizedScheme, *NormalizedPath);

    if (!ExternalId.IsEmpty())
    {
        Url += FString::Printf(TEXT("?external_id=%s"), *FGenericPlatformHttp::UrlEncode(ExternalId));
    }

    return Url;
}

bool UMakePayBlueprintLibrary::IsHttpUrl(const FString& Url)
{
    const FString Lower = Url.ToLower();
    return Lower.StartsWith(TEXT("http://")) || Lower.StartsWith(TEXT("https://"));
}

bool UMakePayBlueprintLibrary::IsTrustedMakePayCheckoutUrl(const FString& CheckoutUrl)
{
    const FString Lower = CheckoutUrl.ToLower();
    if (!Lower.StartsWith(TEXT("https://")))
    {
        return false;
    }

    const FString Host = ExtractHost(CheckoutUrl);
    return Host == TEXT("makepay.io") || Host.EndsWith(TEXT(".makepay.io"));
}

bool UMakePayBlueprintLibrary::OpenCheckoutUrl(const FString& CheckoutUrl, bool bRequireTrustedMakePayHost, FString& ErrorMessage)
{
    if (CheckoutUrl.TrimStartAndEnd().IsEmpty())
    {
        ErrorMessage = TEXT("Checkout URL is required.");
        return false;
    }

    if (bRequireTrustedMakePayHost && !IsTrustedMakePayCheckoutUrl(CheckoutUrl))
    {
        ErrorMessage = TEXT("Checkout URL must use HTTPS and a trusted MakePay host.");
        return false;
    }

    ErrorMessage.Empty();
    FPlatformProcess::LaunchURL(*CheckoutUrl, nullptr, nullptr);
    return true;
}

bool UMakePayBlueprintLibrary::ParseCheckoutReturnUrl(const FString& Url, FMakePayCheckoutResult& Result)
{
    Result = FMakePayCheckoutResult();
    Result.RawUrl = Url;

    if (Url.TrimStartAndEnd().IsEmpty())
    {
        return false;
    }

    TMap<FString, FString> Values;

    int32 QueryIndex = INDEX_NONE;
    if (Url.FindChar(TEXT('?'), QueryIndex))
    {
        AddQueryPairs(Values, Url.Mid(QueryIndex + 1));
    }

    int32 FragmentIndex = INDEX_NONE;
    if (Url.FindChar(TEXT('#'), FragmentIndex))
    {
        AddQueryPairs(Values, Url.Mid(FragmentIndex + 1));
    }

    Result.Status = ParseStatus(GetValue(Values, { TEXT("status"), TEXT("payment_status"), TEXT("state") }));
    Result.PaymentId = GetValue(Values, { TEXT("payment_id"), TEXT("paymentId"), TEXT("id") });
    Result.InvoiceId = GetValue(Values, { TEXT("invoice_id"), TEXT("invoiceId") });
    Result.ExternalId = GetValue(Values, { TEXT("external_id"), TEXT("externalId"), TEXT("order_id"), TEXT("orderId") });

    return Result.Status != EMakePayCheckoutResultStatus::Unknown ||
        !Result.PaymentId.IsEmpty() ||
        !Result.InvoiceId.IsEmpty() ||
        !Result.ExternalId.IsEmpty();
}
