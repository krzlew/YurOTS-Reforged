//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - bring an older database up to date
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __SQLUPGRADE_H
#define __SQLUPGRADE_H

#ifdef __USE_MYSQL__

// sql/schema.sql only runs on an empty database. Each change to it since
// 0.10.0 that an existing database needs is made here, once, at startup.
bool upgradeDatabase();

#endif // __USE_MYSQL__

#endif
