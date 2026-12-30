
#ifndef ROLEMANAGER_H
#define ROLEMANAGER_H

enum class UserRole
{
    Instructor,
    Driver,
    Customer
};

class RoleManager
{
public:
    static UserRole currentRole()
    {
        return role;
    }

    static void setRole(UserRole newRole)
    {
        role = newRole;
    }

private:
    static UserRole role;
};

#endif
