/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TRINITY_ABSTRACTFOLLOWER_H
#define TRINITY_ABSTRACTFOLLOWER_H

#include <atomic>

class Unit;

struct AbstractFollower
{
    public:
        AbstractFollower(Unit* target = nullptr) { SetTarget(target); }
        ~AbstractFollower() { SetTarget(nullptr); }

        void SetTarget(Unit* unit);
        Unit* GetTarget() const { return _target.load(std::memory_order_acquire); }

    private:
        // MP-027: written only by the target (Unit::FollowerAdded/FollowerRemoved/RemoveAllFollowers) together with its
        // follower set, under that target's follower lock during a fan-out. A target that RemoveAllFollowers runs for on
        // another thread nulls this while our own thread may be reading it; a pointer read here stays valid for the rest
        // of the tick because units are only deleted in the serial phase after the fan-out.
        friend class Unit;
        std::atomic<Unit*> _target{ nullptr };
};

#endif
