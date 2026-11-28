// ++C Runtime Library
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License
#ifndef CLSMOD_H
#define CLSMOD_H

#include <class.pph>

CLASS(ModBase)
{
    FIELD(int, id)
    METHOD(int, ident, (void *self))
};
CLASS_EXPORT(ModBase);
METHOD_PROTO(ModBase, int, ident, (void *self));

CLASS(ModChild, ModBase)
{
    BASE(ModBase)
    FIELD(int, extra)
};
CLASS_EXPORT(ModChild);
METHOD_PROTO(ModChild, int, ident, (void *self));

#endif
