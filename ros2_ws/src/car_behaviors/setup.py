from setuptools import find_packages, setup

package_name = 'car_behaviors'

setup(
    name=package_name,
    version='0.1.0',
    packages=find_packages(exclude=['test']),
    data_files=[
        ('share/ament_index/resource_index/packages',
            ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
    ],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='Shashwat Banerjee',
    maintainer_email='shashwatbanerjeegkp@gmail.com',
    description='Behavior nodes (random_walk, stunt_spin) publishing /cmd_vel for the ESP32 car',
    license='MIT',
    tests_require=['pytest'],
    entry_points={
        'console_scripts': [
            'random_walk = car_behaviors.random_walk:main',
            'stunt_spin = car_behaviors.stunt_spin:main',
        ],
    },
)
