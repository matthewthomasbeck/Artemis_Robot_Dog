<?php

namespace App\Http\Middleware;

// People and the gateway Pi use different Cognito logins from this site's user pool.

class CheckCognitoToken
{
    public function person($token)
    {
        return null;
    }

    public function machine($token)
    {
        return null;
    }
}
