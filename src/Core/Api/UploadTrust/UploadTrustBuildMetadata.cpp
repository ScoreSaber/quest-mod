#include "Core/Api/UploadTrust/UploadTrustBuildMetadata.hpp"

#ifndef SCORESABER_OFFICIAL_BUILD_ID
#define SCORESABER_OFFICIAL_BUILD_ID ""
#endif

#ifndef SCORESABER_OFFICIAL_BUILD_CREDENTIAL
#define SCORESABER_OFFICIAL_BUILD_CREDENTIAL ""
#endif

#ifndef SCORESABER_OFFICIAL_ARTIFACT_SHA256
#define SCORESABER_OFFICIAL_ARTIFACT_SHA256 ""
#endif

#ifndef SCORESABER_DEVELOPMENT_UPLOAD_TOKEN
#define SCORESABER_DEVELOPMENT_UPLOAD_TOKEN ""
#endif

#ifndef SCORESABER_DEVELOPMENT_AUTH_NONCE
#define SCORESABER_DEVELOPMENT_AUTH_NONCE ""
#endif

#ifndef SCORESABER_DEVELOPMENT_PLAYER_ID
#define SCORESABER_DEVELOPMENT_PLAYER_ID ""
#endif

#ifndef SCORESABER_DEVELOPMENT_PLAYER_NAME
#define SCORESABER_DEVELOPMENT_PLAYER_NAME ""
#endif

namespace ScoreSaber::Core::Api::UploadTrust
{
    bool UploadTrustBuildMetadata::IsOfficial() const
    {
        return !buildId.empty() && !credential.empty();
    }

    bool UploadTrustBuildMetadata::IsDevelopment() const
    {
        return !IsOfficial() && !developmentUploadToken.empty();
    }

    bool UploadTrustBuildMetadata::HasDevelopmentAuth() const
    {
        return !developmentAuthNonce.empty();
    }

    UploadTrustBuildMetadata UploadTrustBuildMetadata::FromBuildConfig()
    {
        return {
            SCORESABER_OFFICIAL_BUILD_ID,
            SCORESABER_OFFICIAL_BUILD_CREDENTIAL,
            SCORESABER_OFFICIAL_ARTIFACT_SHA256,
            SCORESABER_DEVELOPMENT_UPLOAD_TOKEN,
            SCORESABER_DEVELOPMENT_AUTH_NONCE,
            SCORESABER_DEVELOPMENT_PLAYER_ID,
            SCORESABER_DEVELOPMENT_PLAYER_NAME,
        };
    }
}
