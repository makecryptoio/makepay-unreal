#pragma once

#include "CoreMinimal.h"
#include "MakePayTypes.generated.h"

UENUM(BlueprintType)
enum class EMakePayCheckoutResultStatus : uint8
{
    Unknown UMETA(DisplayName = "Unknown"),
    Paid UMETA(DisplayName = "Paid"),
    Pending UMETA(DisplayName = "Pending"),
    Failed UMETA(DisplayName = "Failed"),
    Canceled UMETA(DisplayName = "Canceled")
};

USTRUCT(BlueprintType)
struct MAKEPAY_API FMakePayCheckoutSessionRequest
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString ExternalId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    int64 AmountMinor = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString Currency;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString CustomerEmail;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString SuccessUrl;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString CancelUrl;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString MetadataJson;

    bool Validate(FString& OutError) const;
};

USTRUCT(BlueprintType)
struct MAKEPAY_API FMakePayCheckoutSessionResponse
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString CheckoutUrl;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString SessionId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString PaymentId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString ExternalId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString ExpiresAt;

    bool IsValid() const;
};

USTRUCT(BlueprintType)
struct MAKEPAY_API FMakePayCheckoutError
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    int32 StatusCode = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString Message;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString ResponseBody;

    static FMakePayCheckoutError Validation(const FString& Message);
    static FMakePayCheckoutError RequestFailed(int32 StatusCode, const FString& Message, const FString& ResponseBody);
};

USTRUCT(BlueprintType)
struct MAKEPAY_API FMakePayCheckoutResult
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    EMakePayCheckoutResultStatus Status = EMakePayCheckoutResultStatus::Unknown;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString PaymentId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString InvoiceId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString ExternalId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MakePay")
    FString RawUrl;

    bool IsPaid() const;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMakePayCheckoutSessionSuccess, const FMakePayCheckoutSessionResponse&, Response);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMakePayCheckoutSessionFailure, const FMakePayCheckoutError&, Error);
