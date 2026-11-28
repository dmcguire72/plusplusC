// ++C Runtime Library
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License
#include "clsmod.h"

CLASS_INFO_ROOT(ModBase);

CONSTRUCTOR(ModBase)
{
    self->id = 7;
    METHOD_LINK(ModBase, ident);
}
DECONSTRUCTOR(ModBase) { (void)self; }

IMPLEMENT(ModBase, int, ident, (void *self))
{
    return ((ModBase *)self)->id;
}

CLASS_INFO(ModChild, ModBase);

CONSTRUCTOR(ModChild)
{
    SUPER_CTOR(self, ModBase);
    self->extra = 35;
    METHOD_LINK(base, ModChild, ident);
}
DECONSTRUCTOR(ModChild) { SUPER_DTOR(self, ModBase); }

IMPLEMENT(ModChild, int, ident, (void *self))
{
    ModChild *c = (ModChild *)self;
    return c->base.id + c->extra;
}
