<?php

namespace App\Http\Controllers;

// A command names its target: onboard or inference. The gateway pulls it and delivers it.

class CommandController
{
    public function store($account, $dog, $command)
    {
        return null;
    }

    public function pull($dog)
    {
        return null;
    }
}
